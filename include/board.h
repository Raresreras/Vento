#ifndef BOARD_H
#define BOARD_H

#include "arch/riscv/trap.h"   // reg_t

// What the shared kernel code needs from a board, beyond the console
// (drivers/uart.h). Each platform implements these in platform/<platform>/.

// Stop the machine for good: QEMU exits, real hardware halts.
void board_poweroff(void) __attribute__((noreturn));

// Acknowledge and handle one interrupt. cause = mcause without the interrupt flag.
void board_irq_dispatch(reg_t cause);

#endif
