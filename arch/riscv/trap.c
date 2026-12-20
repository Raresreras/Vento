#include "arch/riscv/trap.h"
#include "arch/riscv/csr.h"

// trap.S entry point
extern void trap_vector(void);

void trap_init(void)
{
	// jump to trap_vector
	CSR_WRITE(mtvec, (reg_t)trap_vector);
}

// TODO Complete each case
void trap_handler(trapframe_t *tf)
{
	// interrupt
	if (tf->mcause & MCAUSE_INTERRUPT)
	{
		switch (tf->mcause & ~MCAUSE_INTERRUPT) {
		case 7:
			// timer
			return;
		case 3:
			// software
			return;
		case 11:
			// external
			return;
		}
	}

	// exception: hang the system
	for (;;)
    	__asm__ volatile ("wfi");
}
