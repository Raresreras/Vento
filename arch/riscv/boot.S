# boot.S - the very first code that runs.
#
# State at entry (QEMU virt, -bios none):
#   - We are in Machine mode (M-mode), the most privileged RISC-V mode.
#   - Every hart (CPU core) starts here at the same time.
#   - a0 = this hart's ID, a1 = address of the device tree blob (DTB).
#   - No stack, .bss is not guaranteed to be zero, interrupts are off.
#
# Our job: give C a sane environment (one hart, a stack, zeroed .bss),
# then call kmain().

    .section .text.boot, "ax"
    .globl _start
_start:
    # Park every hart except hart 0. Multi-core comes later.
    csrr    t0, mhartid
    bnez    t0, park

    # Install a trap vector early. Without this, any exception (bad
    # pointer, illegal instruction...) jumps to address 0 and the kernel
    # silently runs off into nowhere. With it, we land in trap_hang, which
    # is easy to catch in GDB (`break trap_hang`, then `p/x $mcause`).
    la      t0, trap_hang
    csrw    mtvec, t0

    # Set up the stack (symbol defined in linker.ld).
    la      sp, __stack_top

    # Zero .bss: C assumes uninitialised globals start at 0.
    la      t0, __bss_start
    la      t1, __bss_end
1:  bgeu    t0, t1, 2f
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       1b
2:
    # a0 (hart id) and a1 (DTB pointer) are still intact -> kmain's args.
    call    kmain

    # kmain should never return; if it does, fall through and sleep.
park:
    wfi
    j       park

# Trap handler stub: stop here so we can inspect mcause / mepc / mtval.
    .balign 4                 # mtvec requires 4-byte alignment
    .globl trap_hang
trap_hang:
    wfi
    j       trap_hang
