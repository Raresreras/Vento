// trap.c - the trap handling every board shares.
//
// platform/<board>/trap.S saves the registers and calls trap_handler().
// Exceptions are handled here; interrupts go to the board, because each one
// has its own timer and interrupt controller.

#include "arch/riscv/trap.h"
#include "arch/riscv/csr.h"
#include "board.h"
#include "drivers/uart.h"

//
// Exceptions
// Returns only if the exception was handled and the code can continue
// TODO: name each cause, dump registers, handle ebreak
//
static void handle_exception(trapframe_t *tf)
{
	if (tf->mcause == EXC_M_ECALL) {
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

//
// Called from trap.S for every trap
// Returns the trapframe trap.S resumes. For now that's always the interrupted
// one; the scheduler will return another task's.
//
trapframe_t *trap_handler(trapframe_t *tf)
{
	if (tf->mcause & MCAUSE_INTERRUPT)
		board_irq_dispatch(tf->mcause & ~MCAUSE_INTERRUPT);
	else
		handle_exception(tf);

	return tf;
}
