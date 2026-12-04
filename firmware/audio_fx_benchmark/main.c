#include <neorv32.h>
#include <stdint.h>

#include "audio_regs.h"
#include "axi_timer_regs.h"

#define UART_BAUD_RATE        19200u
#define EXPECTED_CLOCK_HZ     50000000u
#define POLL_LIMIT            1000000u
#define SAMPLE_COUNT          1000u
#define BENCHMARK_LOTS        30u
#define BENCHMARK_VOLUME_Q8   128u
#define INPUT_SEED            0x13579bdfu

typedef struct {
  uint32_t count;
  uint32_t minimum;
  uint32_t maximum;
  uint64_t sum;
  uint64_t sum_squares;
} statistics_t;

static int16_t input_samples[SAMPLE_COUNT];
/* Impede o compilador de eliminar o processamento medido. */
static volatile uint32_t benchmark_sink;

/* ========================================================================== */
/* FUNCOES AUXILIARES                                                        */
/* ========================================================================== */
static void io_fence(void) {
  __asm__ volatile ("fence iorw, iorw" ::: "memory");
}

static void halt_forever(void) {
  while (1) {
    __asm__ volatile ("nop");
  }
}

static void print_u64(uint64_t value) {
  char digits[21];
  uint32_t index = 0u;

  if (value == 0u) {
    neorv32_uart0_putc('0');
    return;
  }

  while ((value != 0u) && (index < sizeof(digits))) {
    digits[index] = (char)('0' + (value % 10u));
    value /= 10u;
    index++;
  }

  while (index != 0u) {
    index--;
    neorv32_uart0_putc(digits[index]);
  }
}

static void print_fixed(uint64_t scaled_value, uint32_t decimal_digits) {
  uint64_t scale = 1u;
  uint64_t integer_part;
  uint32_t fractional_part;
  uint32_t divisor;
  uint32_t digit;

  for (digit = 0u; digit < decimal_digits; digit++) {
    scale *= 10u;
  }

  integer_part = scaled_value / scale;
  fractional_part = (uint32_t)(scaled_value % scale);
  print_u64(integer_part);

  if (decimal_digits != 0u) {
    neorv32_uart0_putc('.');
    divisor = (uint32_t)(scale / 10u);
    while (divisor != 0u) {
      digit = fractional_part / divisor;
      neorv32_uart0_putc((char)('0' + digit));
      fractional_part %= divisor;
      divisor /= 10u;
    }
  }
}

static uint64_t integer_sqrt(uint64_t value) {
  uint64_t result = 0u;
  uint64_t bit = (uint64_t)1u << 62;

  while (bit > value) {
    bit >>= 2;
  }
  while (bit != 0u) {
    if (value >= (result + bit)) {
      value -= result + bit;
      result = (result >> 1) + bit;
    } else {
      result >>= 1;
    }
    bit >>= 2;
  }
  return result;
}

static void statistics_reset(statistics_t *statistics) {
  statistics->count = 0u;
  statistics->minimum = UINT32_MAX;
  statistics->maximum = 0u;
  statistics->sum = 0u;
  statistics->sum_squares = 0u;
}

static void statistics_add(statistics_t *statistics, uint32_t value) {
  statistics->count++;
  if (value < statistics->minimum) {
    statistics->minimum = value;
  }
  if (value > statistics->maximum) {
    statistics->maximum = value;
  }
  statistics->sum += value;
  statistics->sum_squares += (uint64_t)value * value;
}

static uint64_t statistics_mean_milli(const statistics_t *statistics) {
  return (statistics->sum * 1000u) / statistics->count;
}

static uint64_t statistics_stddev_milli(const statistics_t *statistics) {
  uint64_t numerator;

  numerator = ((uint64_t)statistics->count * statistics->sum_squares) -
              (statistics->sum * statistics->sum);
  return (integer_sqrt(numerator) * 1000u) / statistics->count;
}

static int wait_status(uint32_t mask, uint32_t expected) {
  uint32_t count;

  for (count = 0u; count < POLL_LIMIT; count++) {
    if ((AUDIO_READ32(AUDIO_STATUS_OFFSET) & mask) == expected) {
      return 0;
    }
  }
  return -1;
}

/* ========================================================================== */
/* AXI TIMER                                                                 */
/* ========================================================================== */
static void timer_write(uint32_t offset, uint32_t value) {
  AXI_TIMER_REG32(offset) = value;
  io_fence();
}

static uint32_t timer_read(uint32_t offset) {
  uint32_t value;

  io_fence();
  value = AXI_TIMER_REG32(offset);
  io_fence();
  return value;
}

static void timer_start_free_running(void) {
  /* O timer fica contando, cada medicao usa a diferenca entre duas leituras. */
  timer_write(AXI_TIMER_TCSR0_OFFSET, 0u);
  timer_write(AXI_TIMER_TLR0_OFFSET, 0u);
  timer_write(AXI_TIMER_TCSR0_OFFSET, AXI_TIMER_TCSR0_LOAD0);
  timer_write(AXI_TIMER_TCSR0_OFFSET,
              AXI_TIMER_TCSR0_ENT0 | AXI_TIMER_TCSR0_ARHT0);
}

static uint32_t measure_timer_overhead(void) {
  uint32_t start;
  uint32_t end;

  start = timer_read(AXI_TIMER_TCR0_OFFSET);
  end = timer_read(AXI_TIMER_TCR0_OFFSET);
  return end - start;
}

/* ========================================================================== */
/* COPROCESSADOR E MODELO EM SOFTWARE                                        */
/* ========================================================================== */
static int configure_benchmark_path(void) {
  AUDIO_WRITE32(AUDIO_CONTROL_OFFSET, AUDIO_MODE_HARD_CLIP);
  AUDIO_WRITE32(AUDIO_DELAY_OFFSET, 0u);
  AUDIO_WRITE32(AUDIO_FEEDBACK_OFFSET, 0u);
  AUDIO_WRITE32(AUDIO_VOLUME_OFFSET, BENCHMARK_VOLUME_Q8);
  io_fence();

  if ((AUDIO_READ32(AUDIO_CONTROL_OFFSET) & AUDIO_CONTROL_MODE_MASK) !=
      AUDIO_MODE_HARD_CLIP) {
    return -1;
  }
  if ((AUDIO_READ32(AUDIO_DELAY_OFFSET) & 0xffffu) != 0u) {
    return -1;
  }
  if ((AUDIO_READ32(AUDIO_FEEDBACK_OFFSET) & 0xffu) != 0u) {
    return -1;
  }
  if ((AUDIO_READ32(AUDIO_VOLUME_OFFSET) & 0x1ffu) !=
      BENCHMARK_VOLUME_Q8) {
    return -1;
  }
  return 0;
}

static int16_t software_hard_clip_volume(int16_t input) {
  int32_t scaled_audio;
  int32_t clipped_audio;
  int32_t volume_scaled;

  /* Mesma ordem do datapath: hard clip primeiro, volume depois. */
  scaled_audio = (int32_t)input * 16;
  if (scaled_audio > 32767) {
    clipped_audio = 32767;
  } else if (scaled_audio < -32768) {
    clipped_audio = -32768;
  } else {
    clipped_audio = scaled_audio;
  }

  volume_scaled = (clipped_audio * (int32_t)BENCHMARK_VOLUME_Q8) >> 8;
  if (volume_scaled > 32767) {
    return (int16_t)32767;
  }
  if (volume_scaled < -32768) {
    return (int16_t)-32768;
  }
  return (int16_t)volume_scaled;
}

static int hardware_process_sample(int16_t input,
                                   int16_t *output,
                                   uint16_t *latency) {
  uint32_t raw_output;

  if (wait_status(AUDIO_STATUS_READY, AUDIO_STATUS_READY) != 0) {
    return -1;
  }
  AUDIO_WRITE32(AUDIO_IN_OFFSET, (uint32_t)(uint16_t)input);
  io_fence();
  if (wait_status(AUDIO_STATUS_OUT_VALID, AUDIO_STATUS_OUT_VALID) != 0) {
    return -2;
  }

  raw_output = AUDIO_READ32(AUDIO_OUT_OFFSET);
  io_fence();
  *output = (int16_t)(raw_output & 0xffffu);

  if (latency != 0) {
    *latency = (uint16_t)(AUDIO_READ32(AUDIO_IP_INFO_OFFSET) &
                          AUDIO_LATENCY_MASK);
  }
  return 0;
}

/* ========================================================================== */
/* AMOSTRAS E VALIDACAO                                                      */
/* ========================================================================== */
static uint32_t update_signature(uint32_t signature,
                                 int16_t output,
                                 uint32_t index) {
  signature = (signature << 5) | (signature >> 27);
  signature ^= (uint32_t)(uint16_t)output;
  signature += index + 0x9e3779b9u;
  return signature;
}

static void generate_input_vector(void) {
  uint32_t state = INPUT_SEED;
  uint32_t index;

  for (index = 0u; index < SAMPLE_COUNT; index++) {
    state = (state * 1664525u) + 1013904223u;
    input_samples[index] = (int16_t)(state >> 16);
  }

  input_samples[0] = (int16_t)-32768;
  input_samples[1] = (int16_t)-2049;
  input_samples[2] = (int16_t)-2048;
  input_samples[3] = (int16_t)-1;
  input_samples[4] = (int16_t)0;
  input_samples[5] = (int16_t)1;
  input_samples[6] = (int16_t)2047;
  input_samples[7] = (int16_t)2048;
  input_samples[8] = (int16_t)32767;
}

static int validate_equivalence(statistics_t *latency_statistics) {
  uint32_t index;
  uint32_t mismatch_count = 0u;
  int16_t software_output;
  int16_t hardware_output;
  int16_t first_input = 0;
  int16_t first_software = 0;
  int16_t first_hardware = 0;
  uint16_t latency;

  for (index = 0u; index < SAMPLE_COUNT; index++) {
    software_output = software_hard_clip_volume(input_samples[index]);
    if (hardware_process_sample(input_samples[index], &hardware_output,
                                &latency) != 0) {
      neorv32_uart0_printf("Validacao SW x HW: FALHA (timeout %u)\r\n", index);
      return -1;
    }
    statistics_add(latency_statistics, latency);

    if (software_output != hardware_output) {
      if (mismatch_count == 0u) {
        first_input = input_samples[index];
        first_software = software_output;
        first_hardware = hardware_output;
      }
      mismatch_count++;
    }
  }

  if (mismatch_count != 0u) {
    neorv32_uart0_printf(
      "Validacao SW x HW: FALHA | divergencias=%u | entrada=%i | SW=%i | HW=%i\r\n",
      mismatch_count, (int32_t)first_input, (int32_t)first_software,
      (int32_t)first_hardware);
    return -1;
  }

  neorv32_uart0_printf("Validacao SW x HW: PASS (%u/%u)\r\n",
                       SAMPLE_COUNT, SAMPLE_COUNT);
  return 0;
}

/* ========================================================================== */
/* MEDICAO                                                                   */
/* ========================================================================== */
static uint32_t benchmark_software(uint32_t *signature_out) {
  uint32_t start;
  uint32_t end;
  uint32_t signature = 0u;
  uint32_t index;
  int16_t output;

  start = timer_read(AXI_TIMER_TCR0_OFFSET);
  for (index = 0u; index < SAMPLE_COUNT; index++) {
    output = software_hard_clip_volume(input_samples[index]);
    signature = update_signature(signature, output, index);
  }
  end = timer_read(AXI_TIMER_TCR0_OFFSET);

  *signature_out = signature;
  benchmark_sink = signature;
  return end - start;
}

static int benchmark_hardware(uint32_t *cycles_out, uint32_t *signature_out) {
  uint32_t start;
  uint32_t end;
  uint32_t signature = 0u;
  uint32_t index;
  int16_t output;

  start = timer_read(AXI_TIMER_TCR0_OFFSET);
  for (index = 0u; index < SAMPLE_COUNT; index++) {
    if (hardware_process_sample(input_samples[index], &output, 0) != 0) {
      return -1;
    }
    signature = update_signature(signature, output, index);
  }
  end = timer_read(AXI_TIMER_TCR0_OFFSET);

  *cycles_out = end - start;
  *signature_out = signature;
  benchmark_sink = signature;
  return 0;
}

static void print_statistics(const char *label,
                             const statistics_t *statistics,
                             uint32_t samples_per_lot) {
  uint64_t cycles_per_sample_milli;
  uint64_t samples_per_second;

  cycles_per_sample_milli =
    (statistics->sum * 1000u) /
    ((uint64_t)statistics->count * samples_per_lot);
  samples_per_second =
    ((uint64_t)statistics->count * samples_per_lot * EXPECTED_CLOCK_HZ) /
    statistics->sum;

  neorv32_uart0_printf("%s\r\n", label);
  neorv32_uart0_printf("  N             : %u lotes\r\n", statistics->count);
  neorv32_uart0_printf("  Minimo        : %u ciclos/lote\r\n", statistics->minimum);
  neorv32_uart0_printf("  Maximo        : %u ciclos/lote\r\n", statistics->maximum);
  neorv32_uart0_puts("  Media         : ");
  print_fixed(statistics_mean_milli(statistics), 3u);
  neorv32_uart0_puts(" ciclos/lote\r\n  Desvio-padrao : ");
  print_fixed(statistics_stddev_milli(statistics), 3u);
  neorv32_uart0_puts(" ciclos/lote\r\n  Ciclos/amostra: ");
  print_fixed(cycles_per_sample_milli, 3u);
  neorv32_uart0_puts("\r\n  Amostras/s    : ");
  print_u64(samples_per_second);
  neorv32_uart0_puts("\r\n");
}

static void print_latency_statistics(const statistics_t *statistics) {
  neorv32_uart0_puts("Latencia interna\r\n");
  neorv32_uart0_printf("  N             : %u amostras\r\n", statistics->count);
  neorv32_uart0_printf("  Minimo        : %u ciclos\r\n", statistics->minimum);
  neorv32_uart0_printf("  Maximo        : %u ciclos\r\n", statistics->maximum);
  neorv32_uart0_puts("  Media         : ");
  print_fixed(statistics_mean_milli(statistics), 3u);
  neorv32_uart0_puts(" ciclos\r\n  Desvio-padrao : ");
  print_fixed(statistics_stddev_milli(statistics), 3u);
  neorv32_uart0_puts(" ciclos\r\n");
}

/* ========================================================================== */
/* PROGRAMA PRINCIPAL                                                        */
/* ========================================================================== */
int main(void) {
  uint32_t sw_cycles;
  uint32_t hw_cycles;
  uint32_t sw_signature;
  uint32_t hw_signature;
  statistics_t overhead_statistics;
  statistics_t sw_statistics;
  statistics_t hw_statistics;
  statistics_t latency_statistics;
  uint32_t clock_hz;
  uint32_t ip_info;
  uint32_t ip_revision;
  uint32_t lot;
  uint32_t failures = 0u;
  uint64_t overhead_mean_milli;
  uint64_t corrected_mean_milli;
  uint64_t relation_milli;

  neorv32_rte_setup();
  neorv32_uart0_setup(UART_BAUD_RATE, 0);

  neorv32_uart0_puts("\r\n============================================================\r\n");
  neorv32_uart0_puts(" AUDIO FX BENCHMARK\r\n");
  neorv32_uart0_puts("============================================================\r\n\r\n");

  clock_hz = neorv32_sysinfo_get_clk();
  ip_info = AUDIO_READ32(AUDIO_IP_INFO_OFFSET);
  ip_revision = (ip_info & AUDIO_IP_REVISION_MASK) >> AUDIO_IP_REVISION_SHIFT;

  neorv32_uart0_printf("Clock       : %u Hz\r\n", clock_hz);
  neorv32_uart0_printf("Audio FX    : 0x%x\r\n", AUDIO_BASE_ADDR);
  neorv32_uart0_printf("AXI Timer   : 0x%x\r\n", AXI_TIMER_BASE_ADDR);
  neorv32_uart0_printf("Revisao IP  : %u\r\n\r\n", ip_revision);
  neorv32_uart0_puts(
    "Configuracao: hard clip -> volume 0.5 | delay 0 | feedback 0\r\n");
  neorv32_uart0_printf("Entrada     : PRNG seed 0x%x\r\n", INPUT_SEED);
  neorv32_uart0_printf("Amostras    : %u por lote\r\n", SAMPLE_COUNT);
  neorv32_uart0_printf("Lotes       : %u\r\n\r\n", BENCHMARK_LOTS);

  if ((clock_hz != EXPECTED_CLOCK_HZ) ||
      (ip_revision != AUDIO_EXPECTED_REVISION)) {
    neorv32_uart0_puts("Pre-check: FALHA (clock ou revisao do IP)\r\n");
    halt_forever();
  }

  timer_start_free_running();
  if ((timer_read(AXI_TIMER_TCSR0_OFFSET) & AXI_TIMER_TCSR0_ENT0) == 0u) {
    neorv32_uart0_puts("Pre-check: FALHA (AXI Timer desabilitado)\r\n");
    halt_forever();
  }

  if ((AUDIO_READ32(AUDIO_STATUS_OFFSET) & AUDIO_STATUS_REJECTED) != 0u) {
    AUDIO_WRITE32(AUDIO_CONTROL_OFFSET, AUDIO_CONTROL_CLEAR_ERR);
    io_fence();
  }
  if (configure_benchmark_path() != 0) {
    neorv32_uart0_puts("Configuracao do coprocessador: FALHA\r\n");
    halt_forever();
  }

  generate_input_vector();
  statistics_reset(&latency_statistics);
  /* A validacao fica fora dos lotes para nao entrar no tempo medido. */
  if (validate_equivalence(&latency_statistics) != 0) {
    halt_forever();
  }

  statistics_reset(&overhead_statistics);
  statistics_reset(&sw_statistics);
  statistics_reset(&hw_statistics);
  for (lot = 0u; lot < BENCHMARK_LOTS; lot++) {
    statistics_add(&overhead_statistics, measure_timer_overhead());
  }

  for (lot = 0u; lot < BENCHMARK_LOTS; lot++) {
    sw_cycles = benchmark_software(&sw_signature);
    if (benchmark_hardware(&hw_cycles, &hw_signature) != 0) {
      neorv32_uart0_printf("Benchmark: FALHA (timeout no lote %u)\r\n",
                           lot + 1u);
      halt_forever();
    }
    /* A assinatura confirma que os dois caminhos produziram o mesmo lote. */
    if (sw_signature != hw_signature) {
      failures++;
    }
    statistics_add(&sw_statistics, sw_cycles);
    statistics_add(&hw_statistics, hw_cycles);
  }

  neorv32_uart0_puts("\r\nOverhead do AXI Timer\r\n");
  neorv32_uart0_printf("  N             : %u\r\n", overhead_statistics.count);
  neorv32_uart0_printf("  Minimo        : %u ciclos\r\n", overhead_statistics.minimum);
  neorv32_uart0_printf("  Maximo        : %u ciclos\r\n", overhead_statistics.maximum);
  neorv32_uart0_puts("  Media         : ");
  print_fixed(statistics_mean_milli(&overhead_statistics), 3u);
  neorv32_uart0_puts(" ciclos\r\n  Desvio-padrao : ");
  print_fixed(statistics_stddev_milli(&overhead_statistics), 3u);
  neorv32_uart0_puts(" ciclos\r\n");

  neorv32_uart0_puts("\r\n");
  print_statistics("Software", &sw_statistics, SAMPLE_COUNT);
  neorv32_uart0_puts("\r\n");
  print_statistics("Hardware fim a fim", &hw_statistics, SAMPLE_COUNT);

  overhead_mean_milli = statistics_mean_milli(&overhead_statistics);
  if (statistics_mean_milli(&hw_statistics) > overhead_mean_milli) {
    corrected_mean_milli = statistics_mean_milli(&hw_statistics) -
                           overhead_mean_milli;
  } else {
    corrected_mean_milli = 0u;
  }
  neorv32_uart0_puts("  Overhead medio : ");
  print_fixed(overhead_mean_milli, 3u);
  neorv32_uart0_puts(" ciclos/lote\r\n  Media corrigida: ");
  print_fixed(corrected_mean_milli, 3u);
  neorv32_uart0_puts(" ciclos/lote\r\n\r\n");

  print_latency_statistics(&latency_statistics);

  relation_milli = (hw_statistics.sum * 1000u) / sw_statistics.sum;
  neorv32_uart0_puts("\r\nRelacao media HW/SW: ");
  print_fixed(relation_milli, 3u);
  neorv32_uart0_puts("x\r\n");

  if ((AUDIO_READ32(AUDIO_STATUS_OFFSET) & AUDIO_STATUS_REJECTED) != 0u) {
    failures++;
  }

  if (failures == 0u) {
    neorv32_uart0_puts("\r\nResultado final: PASS\r\n");
  } else {
    neorv32_uart0_printf("\r\nResultado final: FALHA (%u erro(s))\r\n",
                         failures);
  }
  neorv32_uart0_puts("============================================================\r\n");

  halt_forever();
  return 0;
}
