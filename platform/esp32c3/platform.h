#ifndef ESP32C3_PLATFORM_H
#define ESP32C3_PLATFORM_H

// Platform specific addresses for the ESP32-C3.
// Source: ESP32-C3 Technical Reference Manual (TRM). Every peripheral
// register here is 32 bits wide and must be accessed as a 32-bit word.

// ============== UART0 ==============
// Espressif's own UART (not a 16550). The ROM bootloader has already set
// it to 115200 8N1 on the default pins (TX = GPIO21, RX = GPIO20).
#define UART0_BASE              0x60000000UL
#define UART_FIFO_REG           (UART0_BASE + 0x00)  // write = send a byte, read = take a byte
#define UART_STATUS_REG         (UART0_BASE + 0x1C)
#define UART_RXFIFO_CNT(s)      ((s) & 0x3FF)        // bytes waiting to be read
#define UART_TXFIFO_CNT(s)      (((s) >> 16) & 0x3FF) // bytes still waiting to be sent
#define UART_FIFO_SIZE          128

// ============== USB-Serial-JTAG ==============
// The chip's built-in USB port: shows up on the PC as /dev/ttyACM0.
// Boards without a USB-to-serial chip (e.g. "SuperMini") only have this.
#define USB_JTAG_BASE           0x60043000UL
#define USB_JTAG_EP1_REG        (USB_JTAG_BASE + 0x00) // write/read one byte
#define USB_JTAG_EP1_CONF_REG   (USB_JTAG_BASE + 0x04)
#define USB_JTAG_WR_DONE        (1U << 0)  // write: send what's in the IN buffer now
#define USB_JTAG_IN_FREE        (1U << 1)  // read: room in the IN (to PC) buffer
#define USB_JTAG_OUT_AVAIL      (1U << 2)  // read: a byte from the PC is waiting

// ============== Watchdogs ==============
// After the ROM boots us, these can be running: each resets the chip after a
// few seconds unless fed or disabled. Every config register is locked;
// writing the key to its WPROTECT register unlocks it, writing 0 locks it again.
#define WDT_WKEY                0x50D83AA1U

// RTC watchdog (RWDT) and super watchdog (SWD), in the RTC_CNTL block
#define RTC_CNTL_BASE           0x60008000UL
#define RTC_CNTL_WDTCONFIG0_REG (RTC_CNTL_BASE + 0x90)
#define RTC_CNTL_WDTWPROTECT_REG (RTC_CNTL_BASE + 0xA8)
#define RTC_CNTL_SWD_CONF_REG   (RTC_CNTL_BASE + 0xAC)
#define RTC_CNTL_SWD_WPROTECT_REG (RTC_CNTL_BASE + 0xB0)
#define RTC_CNTL_SWD_AUTO_FEED_EN (1U << 31) // hardware feeds the SWD itself
#define SWD_WKEY                0x8F1D312AU

// Main system watchdogs (MWDT), one per timer group
#define TIMG0_BASE              0x6001F000UL
#define TIMG1_BASE              0x60020000UL
#define TIMG_WDTCONFIG0(base)   ((base) + 0x48)
#define TIMG_WDTWPROTECT(base)  ((base) + 0x64)
#define TIMG_WDT_CONF_UPDATE_EN (1U << 22)   // latch the new config

// ============== System timer ==============
// Free-running 52-bit counter. Not used yet: will replace QEMU's CLINT
// timer for the scheduler tick.
#define SYSTIMER_BASE           0x60023000UL
#define TIMEBASE_FREQ           16000000UL   // SYSTIMER counts at 16 MHz

#endif
