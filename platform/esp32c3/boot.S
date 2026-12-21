# boot.S - ESP32-C3 entry point.
#
# State at entry:
#   - The ROM bootloader has copied our segments from flash into IRAM/DRAM
#     and jumped to _start (the ELF entry point), in Machine mode.
#   - One hart only. The ROM's stack is still in sp, but we use our own.
#   - Watchdogs may be running; .bss is not zeroed.

    .section .text.boot, "ax"
    .globl _start
_start:
    # Interrupts off until trap_init has set things up
    csrci   mstatus, 8

    # Trap vector early, so a fault lands in trap_hang instead of nowhere.
    # The C3 uses vectored mode: low bit 1, base 256-byte aligned.
    la      t0, trap_hang_table
    ori     t0, t0, 1
    csrw    mtvec, t0

    # Our stack (symbol defined in linker.ld)
    la      sp, __stack_top

    # Zero .bss, one 32-bit word at a time
    la      t0, __bss_start
    la      t1, __bss_end
1:  bgeu    t0, t1, 2f
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       1b
2:
    # Watchdogs off (board.c), before they reset us
    call    esp32c3_early_init

    # kmain(uint64_t hartid, uint64_t dtb): on RV32 each 64-bit argument takes
    # two registers (a0:a1, a2:a3). Hart 0, and there's no device tree.
    li      a0, 0
    li      a1, 0
    li      a2, 0
    li      a3, 0
    call    kmain

park:
    wfi
    j       park

# Early trap table: every entry (exception or interrupt N at base + 4*N)
# goes to trap_hang. Inspect $mcause / $mepc in GDB.
    .balign 256
trap_hang_table:
    .option push
    .option norvc           # 4-byte jumps, so entry N really is at 4*N
    .rept 32
    j       trap_hang
    .endr
    .option pop

    .globl trap_hang
trap_hang:
    wfi
    j       trap_hang
