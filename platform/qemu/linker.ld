/*
 * linker.ld - tells the linker WHERE in memory each part of the kernel goes.
 *
 * QEMU's "virt" machine maps RAM starting at 0x80000000. With `-bios none`,
 * QEMU loads our ELF there and jumps straight to 0x80000000, so the very
 * first instruction of the kernel (_start in boot.S) must sit at that address.
 */

OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS
{
    . = 0x80000000;

    .text : {
        KEEP(*(.text.boot))     /* _start first, so it lands at 0x80000000 */
        *(.text .text.*)
    }

    .rodata : ALIGN(16) {
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
    }

    .data : ALIGN(16) {
        *(.data .data.*)
        *(.sdata .sdata.*)
    }

    .bss : ALIGN(16) {
        __bss_start = .;
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
        __bss_end = .;
    }

    /* 16 KiB boot stack, right after .bss. Stack grows downward, so the
     * initial stack pointer is the TOP (highest address) of this region. */
    . = ALIGN(16);
    __stack_bottom = .;
    . += 16K;
    __stack_top = .;

    __kernel_end = .;

    /* Discard stuff we never want in a bare-metal image. */
    /DISCARD/ : {
        *(.comment)
        *(.note .note.*)
        *(.eh_frame .eh_frame_hdr)
        *(.riscv.attributes)
    }
}
