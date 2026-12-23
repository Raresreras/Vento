// drivers/uart.c - ESP32-C3 implementation of include/drivers/uart.h.
//
// Output goes to BOTH UART0 and the built-in USB-Serial-JTAG, and input is
// taken from whichever has a byte. So it works on boards with a USB-to-serial
// chip (/dev/ttyUSB0 -> UART0) and on boards wired straight to the chip's USB
// (/dev/ttyACM0 -> USB-Serial-JTAG), with no setting to change.

#include <stdint.h>
#include "drivers/uart.h"
#include "arch/riscv/trap.h"   // MMIO32

// How long to wait for the PC to read the USB buffer before giving up.
// With no terminal open, the buffer fills and never empties: without a
// limit every write would hang forever.
//
// Each byte goes out as its own USB packet, and the PC only collects a
// packet about once per millisecond (USB full-speed frame). So the limit
// must be far above 1 ms, or a normal wait counts as "nobody's listening"
// and the rest of the string gets dropped. 1,000,000 polls is roughly
// 50-500 ms depending on CPU clock; it's only paid once, when no terminal
// is open, because after that usb_stalled skips the waiting.
#define USB_WAIT_LOOPS 1000000

static int usb_stalled;   // set after a timeout: don't wait on USB again

static void usb_putc(char c)
{
	if (usb_stalled) {
		// Only use USB again once the PC has made room (terminal opened)
		if (!(MMIO32(USB_JTAG_EP1_CONF_REG) & USB_JTAG_IN_FREE))
			return;
		usb_stalled = 0;
	}

	for (int i = 0; !(MMIO32(USB_JTAG_EP1_CONF_REG) & USB_JTAG_IN_FREE); i++) {
		if (i == USB_WAIT_LOOPS) {
			usb_stalled = 1;   // nobody's listening: drop the byte
			return;
		}
	}
	MMIO32(USB_JTAG_EP1_REG) = (uint8_t)c;
	MMIO32(USB_JTAG_EP1_CONF_REG) = USB_JTAG_WR_DONE;   // send it now
}

static void uart0_putc(char c)
{
	// Leave a little room: wait while the TX FIFO is (almost) full
	while (UART_TXFIFO_CNT(MMIO32(UART_STATUS_REG)) >= UART_FIFO_SIZE - 2)
		;
	MMIO32(UART_FIFO_REG) = (uint8_t)c;
}

void uart_putc(char c)
{
	uart0_putc(c);
	usb_putc(c);
}

void uart_puts(const char *s)
{
	while (*s) {
		if (*s == '\n')
			uart_putc('\r');    // terminals want CR+LF
		uart_putc(*s++);
	}
}

void uart_puthex(uint64_t v)
{
	uart_puts("0x");
	for (int shift = 60; shift >= 0; shift -= 4)
		uart_putc("0123456789abcdef"[(v >> shift) & 0xf]);
}

int uart_try_getc(uint8_t *c)
{
	if (UART_RXFIFO_CNT(MMIO32(UART_STATUS_REG))) {
		*c = (uint8_t)MMIO32(UART_FIFO_REG);
		return 0;
	}
	if (MMIO32(USB_JTAG_EP1_CONF_REG) & USB_JTAG_OUT_AVAIL) {
		*c = (uint8_t)MMIO32(USB_JTAG_EP1_REG);
		return 0;
	}
	return -1;
}

void uart_getc(uint8_t *c)
{
	while (uart_try_getc(c) != 0)
		;   // wait until either port receives a byte
}

// TODO: receive interrupts need the interrupt matrix (milestone 2).
// Until then input is polled, and these do nothing.
void uart_init_irq(void) { }
void uart_handle_irq(void) { }
