/*
 * linker.ld - ESP32-C3 memory layout.
 *
 * The C3's internal SRAM is seen through two windows onto the SAME memory:
 *   IRAM 0x40380000.. (instruction bus: code)  ==  DRAM 0x3FC80000.. (data bus)
 *   i.e. DRAM address = IRAM address - 0x700000.
 * (IRAM 0x4037C000..0x4037FFFF is the instruction cache: not ours.)
 * Code must run from IRAM; data (including string constants) must be read
 * through DRAM. So the two regions below must not overlap physically.
 *
 *   IRAM 0x40380000 +64K  -> physically 0x3FC80000..0x3FC90000
 *   DRAM 0x3FC90000 +128K -> right after it, nothing shared
 *
 * We stay well below 0x3FCD0000: the top of DRAM holds the ROM bootloader's
 * own data and stack while it is loading us.
 *
 * The ROM loads these segments from flash (esptool elf2image) and jumps to
 * _start, the ELF entry point.
 */

OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    iram (rx)  : ORIGIN = 0x40380000, LENGTH = 64K
    dram (rw)  : ORIGIN = 0x3FC90000, LENGTH = 128K
}

SECTIONS
{
    .text : {
        KEEP(*(.text.boot))     /* _start first */
        *(.text .text.*)
    } > iram

    .rodata : ALIGN(16) {
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
    } > dram

    .data : ALIGN(16) {
        *(.data .data.*)
        *(.sdata .sdata.*)
    } > dram

    .bss (NOLOAD) : ALIGN(16) {
        __bss_start = .;
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
        __bss_end = .;
    } > dram

    /* 16 KiB stack after .bss; it grows downward from __stack_top. */
    .stack (NOLOAD) : ALIGN(16) {
        __stack_bottom = .;
        . += 16K;
        __stack_top = .;
    } > dram

    __kernel_end = .;

    /DISCARD/ : {
        *(.comment)
        *(.note .note.*)
        *(.eh_frame .eh_frame_hdr)
        *(.riscv.attributes)
    }
}
