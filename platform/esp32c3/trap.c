// trap.c - ESP32-C3 trap setup and handler.
//
// Milestone 1: exceptions only. Interrupts stay off: the timer (SYSTIMER)
// and device interrupts (interrupt matrix) come later and will replace
// QEMU's CLINT/PLIC code from platform/qemu/trap.c.

#include "arch/riscv/trap.h"
#include "arch/riscv/csr.h"
#include "drivers/uart.h"

// trap.S: table of 32 jumps, 256-byte aligned
extern void trap_vector(void);

void trap_init(void)
{
	// Vectored mode (low bit = 1): the only mode the C3 supports
	CSR_WRITE(mtvec, (reg_t)trap_vector | 1);

	// TODO: SYSTIMER tick + interrupt matrix, then enable mie/mstatus.MIE
}

static void handle_exception(trapframe_t *tf)
{
	if (tf->mcause == 11) {     // ecall from M-mode
		tf->mepc += 4;          // skip the ecall, or mret lands back on it
		return;
	}

	uart_puts("\n[trap] exception mcause=");
	uart_puthex(tf->mcause);
	uart_puts(" mepc=");
	uart_puthex(tf->mepc);
	uart_puts(" mtval=");
	uart_puthex(tf->mtval);
	uart_puts("\n");

	for (;;)
		__asm__ volatile ("wfi");
}

void trap_handler(trapframe_t *tf)
{
	if (tf->mcause & MCAUSE_INTERRUPT) {
		// None are enabled yet; on the C3 the code is the CPU line (1-31)
		uart_puts("\n[trap] unexpected interrupt, line ");
		uart_puthex(tf->mcause & ~MCAUSE_INTERRUPT);
		uart_puts("\n");
		return;
	}

	handle_exception(tf);
}
