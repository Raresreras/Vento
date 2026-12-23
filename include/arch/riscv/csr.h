// Control and Status Registers Macros

#ifndef ARCH_RISCV_CSR_H
#define ARCH_RISCV_CSR_H

#include <stdint.h>

// Read a CSR and return its value
#define CSR_READ(csr)													\
({																		\
	unsigned long csr_tmp;												\
	__asm__ volatile ("csrr %0, " #csr : "=r"(csr_tmp) :: "memory");	\
	csr_tmp;															\
})

// Set the value of a CSR
#define CSR_WRITE(csr, val)												\
({																		\
	unsigned long val_temp = (unsigned long)(val);						\
	__asm__ volatile ("csrw " #csr ", %0" :: "r"(val_temp) : "memory");	\
})

// Set bits
#define CSR_SET(csr, mask)												\
({																		\
	unsigned long mask_temp = (unsigned long)(mask);					\
	__asm__ volatile ("csrs " #csr ", %0" :: "r"(mask_temp) : "memory");\
})

// Clear bits
#define CSR_CLEAR(csr, mask)											\
({																		\
	unsigned long mask_temp = (unsigned long)(mask);					\
	__asm__ volatile ("csrc " #csr ", %0" :: "r"(mask_temp) : "memory");\
})

// Masks
//
// Machine status bits
// (global machine state)
//

// Machine Interrupt Enable
// (CPU ignores machine-mode interrupts while it's 0)
#define MSTATUS_MIE		(1UL << 3)
// Machine Previous Interrupt Enable
// (Saved value of the MIE before the trap)
#define MSTATUS_MPIE	(1UL << 7)

//
// mie / mip bits
// mie says which interrupt sources are allowed; mip says which are currently waiting
//

// Machine Software Interrupt
#define MIE_MSIE 	(1UL << 3)
// Machine Timer Interrupt
#define MIE_MTIE 	(1UL << 7)
// Machine External Interrupt
#define MIE_MEIE 	(1UL << 11)

//
// mcause
// top bit = interrupt flag
// 1 means the trap was an interrupt, 0 means an exception
//
// the lower bits give specific code
#define MCAUSE_INTERRUPT (1UL << (sizeof(uintptr_t) * 8 - 1))

//
// Cause codes
// Put by the CPU in the mcause
//
#define IRQ_M_SOFT   3
#define IRQ_M_TIMER  7
#define IRQ_M_EXT    11

// Exceptions (interrupt flag = 0)
#define EXC_M_ECALL  11     // ecall from M-mode

#endif
