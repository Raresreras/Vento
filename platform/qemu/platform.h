#ifndef PLATFORM_H
#define PLATFORM_H

// Platform specific defaults and variables
// This header file is for the qemu testing environment

// ============== Power off: QEMU virt's "sifive_test" device at 0x100000 ==============
// Writing 0x5555 here makes QEMU exit cleanly. Handy for `make run`.
#define SYSCTL_BASE 	0x00100000UL   // QEMU "sifive_test" device
#define SYSCTL_POWEROFF 0x5555
#define SYSCTL_REBOOT 	0x7777

// ============== UART: NS16550A serial port at 0x10000000 on QEMU virt ==============
// With -nographic, QEMU connects this UART to your terminal.
#define UART_BASE   0x10000000UL
#define UART_THR    0   // Transmit Holding Register (write a byte here)
#define UART_LSR    5   // Line Status Register
#define LSR_THRE    (1 << 5) // "Transmitter empty, ready for next byte"
#define UART_RBR 	0 // Receive buffer registry, "Read a byte here"
#define LSR_DR		(1 << 0) // "Data ready", at least 1 byte is waiting

#endif
