#ifndef ARCH_RISCV_TRAP_H
#define ARCH_RISCV_TRAP_H

#include <stdint.h>

// Registry variable typedef
// 4 bytes for RV32
// 8 bytes for RV64
typedef uintptr_t reg_t;

#define TIMER_INTERVAL (TIMEBASE_FREQ / 100) // 10 ms tick

// Shortcuts for reading and writing a hardware register at a given address
// a in this case is just the value of an address
#define MMIO32(a) (*(volatile uint32_t *)(a))
#define MMIO64(a) (*(volatile uint64_t *)(a))

typedef struct {
	reg_t ra, sp, gp, tp;
	reg_t t0, t1, t2;
	reg_t s0, s1;
	reg_t a0, a1, a2, a3, a4, a5, a6, a7;
	reg_t s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
	reg_t t3, t4, t5, t6;
	reg_t mepc, mstatus, mcause, mtval;
} trapframe_t;

// Per board (platform/<platform>/trap.c): set mtvec, enable interrupts
void trap_init(void);

// Shared (kernel/trap.c): called from trap.S, returns the trapframe to resume
trapframe_t *trap_handler(trapframe_t *tf);

#endif
