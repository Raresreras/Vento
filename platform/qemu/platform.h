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
#define UART_THR    0   		// Transmit Holding Register (write a byte here)
#define UART_LSR    5   		// Line Status Register
#define LSR_THRE    (1 << 5) 	// "Transmitter empty, ready for next byte"
#define UART_RBR 	0 			// Receive buffer registry, "Read a byte here"
#define LSR_DR		(1 << 0) 	// "Data ready", at least 1 byte is waiting

// ============== CLINT: core-local timer + software interrupts ==============
// Timer and software interrupts
#define CLINT_BASE          0x02000000UL
#define CLINT_MSIP(h)       (CLINT_BASE + 4 * (h))            // 32-bit, write 1/0
#define CLINT_MTIMECMP(h)   (CLINT_BASE + 0x4000 + 8 * (h))   // 64-bit
#define CLINT_MTIME         (CLINT_BASE + 0xBFF8)             // 64-bit, free-running
#define TIMEBASE_FREQ       10000000UL                        // QEMU virt: 10 MHz

// ============== PLIC: external interrupts ==============
// On QEMU virt, hart h has context 2h (M-mode) and 2h+1 (S-mode)
// Device interrupts
#define PLIC_BASE           0x0C000000UL
#define PLIC_PRIORITY(irq)  (PLIC_BASE + 4 * (irq))
#define PLIC_MENABLE(h)     (PLIC_BASE + 0x2000   + 0x100  * (h))
#define PLIC_MTHRESHOLD(h)  (PLIC_BASE + 0x200000 + 0x2000 * (h))
#define PLIC_MCLAIM(h)      (PLIC_BASE + 0x200004 + 0x2000 * (h))

#define UART_IRQ    10
#define UART_IER    1           // Interrupt Enable Register
#define IER_RDI     (1 << 0)    // "Received data available" interrupt

#endif
