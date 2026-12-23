// trap.c - ESP32-C3 trap setup and interrupts.
// Exceptions and trap_handler are shared: see kernel/trap.c.
//
// Milestone 1: exceptions only. Interrupts stay off: the timer (SYSTIMER)
// and device interrupts (interrupt matrix) come later and will replace
// QEMU's CLINT/PLIC code from platform/qemu/trap.c.

#include "arch/riscv/trap.h"
#include "arch/riscv/csr.h"
#include "board.h"
#include "drivers/uart.h"

// trap.S: table of 32 jumps, 256-byte aligned
extern void trap_vector(void);

void trap_init(void)
{
	// Vectored mode (low bit = 1): the only mode the C3 supports
	CSR_WRITE(mtvec, (reg_t)trap_vector | 1);

	// TODO: SYSTIMER tick + interrupt matrix, then enable mie/mstatus.MIE
}

//
// Interrupts: called by trap_handler (kernel/trap.c)
//
void board_irq_dispatch(reg_t cause)
{
	// None are enabled yet; on the C3 the cause is the CPU line (1-31)
	uart_puts("\n[trap] unexpected interrupt, line ");
	uart_puthex(cause);
	uart_puts("\n");
}
