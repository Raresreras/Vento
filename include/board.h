#ifndef BOARD_H
#define BOARD_H

// What the shared kernel code needs from a board, beyond the console
// (drivers/uart.h). Each platform implements these in platform/<platform>/board.c.

// Stop the machine for good: QEMU exits, real hardware halts.
void board_poweroff(void) __attribute__((noreturn));

#endif
