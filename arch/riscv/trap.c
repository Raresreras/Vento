// TODO COMMENT HERE

#include "arch/riscv/trap.h"
#include "arch/riscv/csr.h"
#include "qemu/platform.h"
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
static void handle_timer(trapframe_t *tf)
{
	(void)tf;
	ticks++;
	timer_set_next();
	// TODO later: if (ticks % SLICE == 0) schedule(tf);
}

//
// Software
//
static void handle_software(trapframe_t *tf)
{
	(void)tf;
	MMIO32(CLINT_MSIP(hartid())) = 0;   // acknowledge, or it fires forever
	// TODO later: handle inter-hart messages here
}

//
// External
//
static void handle_external(trapframe_t *tf)
{
	(void)tf;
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
// Exceptions (placeholder)
// TODO: name each cause, dump registers, handle ebreak
//
static void handle_exception(trapframe_t *tf)
{
    if (tf->mcause == 11) {         // ecall from M-mode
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
// Principal trap handler function
//
void trap_handler(trapframe_t *tf)
{
	// interrupt
	if (tf->mcause & MCAUSE_INTERRUPT)
	{
		switch (tf->mcause & ~MCAUSE_INTERRUPT) {
		case IRQ_M_TIMER:
			handle_timer(tf);
			return;
		case IRQ_M_SOFT:
			handle_software(tf);
			return;
		case IRQ_M_EXT:
			handle_external(tf);
			return;
		default:
			// Unknown interrupt
			uart_puts("\n[trap] unknown interrupt, mcause=");
			uart_puthex(tf->mcause);
			uart_puts("\n");
			return;
		}
	}

	// exception
	handle_exception(tf);

	// system hang in case we reach this point of code somehow
	for (;;)
		__asm__ volatile ("wfi");
}
