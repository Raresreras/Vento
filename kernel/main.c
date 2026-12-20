/*
 * main.c - the kernel's C entry point.
 *
 * No libc here: no printf, no malloc. We talk to hardware directly through
 * memory-mapped I/O (MMIO): reading/writing special addresses that are
 * wired to devices instead of RAM.
 */
#include <stdint.h>
#include "qemu/platform.h"
#include "arch/riscv/trap.h"

#include "drivers/uart.h"

static void __attribute__((noreturn)) poweroff(void)
{
    *(volatile uint32_t *)SYSCTL_BASE = SYSCTL_POWEROFF;
    for (;;)
        ;
}

/* ---- Entry ------------------------------------------------------------- */
void kmain(uint64_t hartid, uint64_t dtb)
{
	// Kernel inits
	trap_init();

	// This should trigger a trap (exception)
	__asm__ volatile ("ecall");

    uart_puts("\ncinciOS booting...\n");
    uart_puts("  hart id: ");
    uart_puthex(hartid);
    uart_puts("\n  dtb at:  ");
    uart_puthex(dtb);
    uart_puts("\nHello from RISC-V kernel land!\n");

    uart_puts("Type something ('q' to power off):\n");

    /* Echo every byte back until we get a 'q'. */
    for (;;) {
        uint8_t c;
        uart_getc(&c);          /* blocks until a key is pressed */

        if (c == 'q')
            break;
        if (c == '\r')          /* terminals send CR when you press Enter */
            c = '\n';

        if (c == '\n')
            uart_puts("\n");    /* uart_puts turns this into CR+LF */
        else
            uart_putc((char)c);
    }

    uart_puts("\nPowering off.\n");
    poweroff();
}
