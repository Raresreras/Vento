#include "drivers/uart.h"
#include <stdint.h>

// `volatile` tells the compiler every access matters and must really happen:
// without it, the compiler could merge or delete these "useless" writes. */
static volatile uint8_t *const uart = (volatile uint8_t *)UART_BASE;

//
// Turn on the "received data available" interrupt
//
void uart_init_irq(void)
{
	uart[UART_IER] = IER_RDI;
}

//
// Called from the trap handler when the PLIC reports UART_IRQ
//
void uart_handle_irq(void)
{
	while(uart[UART_LSR] & LSR_DR) {
		uint8_t c = uart[UART_RBR];

		if (c == '\r')
            c = '\n';
        if (c == '\n')
            uart_puts("\n");
        else
            uart_putc((char)c);
	}
}

void uart_putc(char c)
{
	while ((uart[UART_LSR] & LSR_THRE) == 0)
	{
		   /* wait until the UART can take another byte */
	}
	uart[UART_THR] = (uint8_t)c;
}

void uart_puts(const char *s)
{
	while (*s) {
		if (*s == '\n')
			uart_putc('\r');    /* terminals want CR+LF */
		uart_putc(*s++);
	}
}

void uart_puthex(uint64_t v)
{
	uart_puts("0x");
	for (int shift = 60; shift >= 0; shift -= 4)
		uart_putc("0123456789abcdef"[(v >> shift) & 0xf]);
}

void uart_getc(uint8_t *c)
{
	while ((uart[UART_LSR] & LSR_DR) == 0)
	{
		// waiting until the UART receives a byte
	}
	*c = uart[UART_RBR];
}
