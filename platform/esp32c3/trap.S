# trap.S - ESP32-C3 entry/exit for every M-mode trap.
#
# Same job as platform/qemu/trap.S (save a trapframe_t, call trap_handler,
# restore, mret), with two differences:
#   - RV32: registers are 4 bytes, so sw/lw and a 4-byte slot per register.
#   - The C3 only does vectored traps: exceptions go to mtvec base, interrupt N
#     to base + 4*N. So trap_vector is a table of 32 jumps to one common entry.

	.equ REGBYTES, 4
	.equ FRAME, 144		# 35 * 4 = 140, rounded up to 16

	.macro SAVE r, i
		sw \r, (\i*REGBYTES)(sp)
	.endm

	.macro LOAD r, i
		lw \r, (\i*REGBYTES)(sp)
	.endm

	.section .text
	.balign 256		# vectored mtvec base must be 256-byte aligned
	.globl trap_vector
trap_vector:
	.option push
	.option norvc		# 4-byte jumps, so entry N really is at 4*N
	.rept 32
	j trap_entry
	.endr
	.option pop

trap_entry:
	addi sp, sp, -FRAME
	SAVE ra,0;  SAVE gp,2;  SAVE tp,3
	SAVE t0,4;  SAVE t1,5;  SAVE t2,6
	SAVE s0,7;  SAVE s1,8
	SAVE a0,9;  SAVE a1,10; SAVE a2,11; SAVE a3,12
	SAVE a4,13; SAVE a5,14; SAVE a6,15; SAVE a7,16
	SAVE s2,17; SAVE s3,18; SAVE s4,19; SAVE s5,20; SAVE s6,21
	SAVE s7,22; SAVE s8,23; SAVE s9,24; SAVE s10,25; SAVE s11,26
	SAVE t3,27; SAVE t4,28; SAVE t5,29; SAVE t6,30

	addi t0, sp, FRAME
	SAVE t0, 1 # original sp

	csrr t0, mepc;    SAVE t0,31
	csrr t0, mstatus; SAVE t0,32
	csrr t0, mcause;  SAVE t0,33
	csrr t0, mtval;   SAVE t0,34

	mv a0, sp
	call trap_handler
	mv sp, a0		# resume the trapframe it returned (maybe another task's)

	LOAD t0,31; csrw mepc, t0
	LOAD t0,32; csrw mstatus, t0
	LOAD ra,0;  LOAD gp,2;  LOAD tp,3
	LOAD t0,4;  LOAD t1,5;  LOAD t2,6
	LOAD s0,7;  LOAD s1,8
	LOAD a0,9;  LOAD a1,10; LOAD a2,11; LOAD a3,12
	LOAD a4,13; LOAD a5,14; LOAD a6,15; LOAD a7,16
	LOAD s2,17; LOAD s3,18; LOAD s4,19; LOAD s5,20; LOAD s6,21
	LOAD s7,22; LOAD s8,23; LOAD s9,24; LOAD s10,25; LOAD s11,26
	LOAD t3,27; LOAD t4,28; LOAD t5,29; LOAD t6,30
	addi sp, sp, FRAME
	mret
