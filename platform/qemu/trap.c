// trap.c - QEMU virt trap setup and interrupts (CLINT timer, PLIC devices).
// Exceptions and trap_handler are shared: see kernel/trap.c.

#include "arch/riscv/trap.h"
#include "arch/riscv/csr.h"
#include "qemu/platform.h"
#include "board.h"
#include "drivers/uart.h"

volatile uint64_t ticks;

//
// trap.S entry point
//
extern void trap_vector(void);

//
// Returns the number of the core
//
static inline reg_t hartid(void) { return CSR_READ(mhartid); }

//
// Platform-Level Interrupt Controller configuration
//
static void plic_init()
{
	reg_t h = hartid();
	MMIO32(PLIC_PRIORITY(UART_IRQ)) = 1; // give UART a priority (0 = off)
	MMIO32(PLIC_MENABLE(h)) |= (1U << UART_IRQ); // irqs 0..31 live in word 0
	MMIO32(PLIC_MTHRESHOLD(h)) = 0; // accept any priority > 0
}

//
// Set the next interrupt, INTERRUPT_INTERVAL from now
//
static void timer_set_next()
{
	MMIO64(CLINT_MTIMECMP(hartid())) = MMIO64(CLINT_MTIME) + TIMER_INTERVAL;
}

// Handlers
//
// Timer
//
static void handle_timer(void)
{
	ticks++;
	timer_set_next();
	// TODO later: if (ticks % SLICE == 0) request a reschedule
}

//
// Software
//
static void handle_software(void)
{
	MMIO32(CLINT_MSIP(hartid())) = 0;   // acknowledge, or it fires forever
	// TODO later: handle inter-hart messages here
}

//
// External
//
static void handle_external(void)
{
	reg_t h = hartid();
	// claim the device which interrupted
	uint32_t irq = MMIO32(PLIC_MCLAIM(h));

	if (irq == 0)
		return;

	// Handle the interrupt
	switch (irq) {
	case UART_IRQ:
		uart_handle_irq();
		break;
	default:
		uart_puts("\n[trap] unexpected external irq ");
		uart_puthex(irq);
		uart_puts("\n");
		break;
	}

	// complete: same register, write back
	MMIO32(PLIC_MCLAIM(h)) = irq;
}

//
// Kernel trap initialization
//
void trap_init(void)
{
	// Where to jump (to trap_vector)
	CSR_WRITE(mtvec, (reg_t)trap_vector);

	// Timer starts the hearthbeat; schedule first tick of the kernel
	timer_set_next();
	plic_init();

	// Interrupts set ready to be handled
	CSR_SET(mie, MIE_MTIE | MIE_MSIE | MIE_MEIE);
	CSR_SET(mstatus, MSTATUS_MIE);
}

//
// Interrupts: called by trap_handler (kernel/trap.c)
//
void board_irq_dispatch(reg_t cause)
{
	switch (cause) {
	case IRQ_M_TIMER:
		handle_timer();
		return;
	case IRQ_M_SOFT:
		handle_software();
		return;
	case IRQ_M_EXT:
		handle_external();
		return;
	default:
		// Unknown interrupt
		uart_puts("\n[trap] unknown interrupt, cause=");
		uart_puthex(cause);
		uart_puts("\n");
		return;
	}
}
