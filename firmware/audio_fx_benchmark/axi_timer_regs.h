#ifndef AXI_TIMER_REGS_H
#define AXI_TIMER_REGS_H

#include <stdint.h>

#define AXI_TIMER_BASE_ADDR       0x41C00000u
#define AXI_TIMER_TCSR0_OFFSET    0x00u
#define AXI_TIMER_TLR0_OFFSET     0x04u
#define AXI_TIMER_TCR0_OFFSET     0x08u

#define AXI_TIMER_TCSR0_ARHT0     0x00000010u
#define AXI_TIMER_TCSR0_LOAD0     0x00000020u
#define AXI_TIMER_TCSR0_ENT0      0x00000080u

#define AXI_TIMER_REG32(offset) (*(volatile uint32_t *)(AXI_TIMER_BASE_ADDR + (uint32_t)(offset)))

#endif
