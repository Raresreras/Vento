/*
 * main.c - the kernel's C entry point.
 *
 * No libc here: no printf, no malloc. We talk to hardware directly through
 * memory-mapped I/O (MMIO): reading/writing special addresses that are
 * wired to devices instead of RAM.
 */
#include <stdint.h>

/* ---- UART: NS16550A serial port at 0x10000000 on QEMU virt ------------- */
/* With -nographic, QEMU connects this UART to your terminal. */
#define UART_BASE   0x10000000UL
#define UART_THR    0   /* Transmit Holding Register (write a byte here) */
#define UART_LSR    5   /* Line Status Register */
#define LSR_THRE    (1 << 5) /* "Transmitter empty, ready for next byte" */

/* `volatile` tells the compiler every access matters and must really happen:
 * without it, the compiler could merge or delete these "useless" writes. */
static volatile uint8_t *const uart = (volatile uint8_t *)UART_BASE;

static void uart_putc(char c)
{
    while ((uart[UART_LSR] & LSR_THRE) == 0)
        ;   /* wait until the UART can take another byte */
    uart[UART_THR] = (uint8_t)c;
}

static void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n')
            uart_putc('\r');    /* terminals want CR+LF */
        uart_putc(*s++);
    }
}

static void uart_puthex(uint64_t v)
{
    uart_puts("0x");
    for (int shift = 60; shift >= 0; shift -= 4)
        uart_putc("0123456789abcdef"[(v >> shift) & 0xf]);
}

/* ---- Power off: QEMU virt's "sifive_test" device at 0x100000 ----------- */
/* Writing 0x5555 here makes QEMU exit cleanly. Handy for `make run`. */
#define TEST_BASE   0x100000UL
#define TEST_PASS   0x5555

static void __attribute__((noreturn)) poweroff(void)
{
    *(volatile uint32_t *)TEST_BASE = TEST_PASS;
    for (;;)
        ;
}

/* ---- Entry ------------------------------------------------------------- */
void kmain(uint64_t hartid, uint64_t dtb)
{
    uart_puts("\ncinciOS booting...\n");
    uart_puts("  hart id: ");
    uart_puthex(hartid);
    uart_puts("\n  dtb at:  ");
    uart_puthex(dtb);
    uart_puts("\nHello from RISC-V kernel land!\n");

    poweroff();   /* remove this once the kernel has real work to do */
}
