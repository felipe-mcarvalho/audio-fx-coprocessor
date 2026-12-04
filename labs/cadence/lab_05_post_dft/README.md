# Lab 05 - Simulacao funcional pos-DFT

Executa as 19 verificacoes dirigidas contra a netlist com DFT, mantendo `SE=0`
e `scan_in=0`.

```bash
bash labs/cadence/lab_05_post_dft/run.sh
```

Resultado esperado:

```text
AUDIO_FX_PERIPHERAL PASS | 19 verificacoes
```

Log:

```text
asic/xcelium/results/audio_fx_peripheral_dft_functional.log
```

Este laboratorio verifica o modo funcional. O deslocamento serial com `SE=1`
nao foi validado e nao e executado por este script.
