// board.c - ESP32-C3 board functions.

#include <stdint.h>
#include "platform.h"
#include "board.h"
#include "arch/riscv/trap.h"   // MMIO32

// Turn off one timer-group watchdog (MWDT).
static void timg_wdt_disable(uintptr_t base)
{
	MMIO32(TIMG_WDTWPROTECT(base)) = WDT_WKEY;           // unlock
	MMIO32(TIMG_WDTCONFIG0(base)) = 0;                   // enable bit (31) off
	MMIO32(TIMG_WDTCONFIG0(base)) = TIMG_WDT_CONF_UPDATE_EN; // apply it
	MMIO32(TIMG_WDTWPROTECT(base)) = 0;                  // lock
}

//
// Called from boot.S before kmain, so the chip doesn't reset under us.
//
void esp32c3_early_init(void)
{
	// RTC watchdog: armed by the ROM during flash boot
	MMIO32(RTC_CNTL_WDTWPROTECT_REG) = WDT_WKEY;
	MMIO32(RTC_CNTL_WDTCONFIG0_REG) = 0;
	MMIO32(RTC_CNTL_WDTWPROTECT_REG) = 0;

	// Super watchdog: can't be turned off, but hardware can feed it for us
	MMIO32(RTC_CNTL_SWD_WPROTECT_REG) = SWD_WKEY;
	MMIO32(RTC_CNTL_SWD_CONF_REG) |= RTC_CNTL_SWD_AUTO_FEED_EN;
	MMIO32(RTC_CNTL_SWD_WPROTECT_REG) = 0;

	// Timer group watchdogs
	timg_wdt_disable(TIMG0_BASE);
	timg_wdt_disable(TIMG1_BASE);
}

//
// No power-off switch on this chip: just stop. Reset button to restart.
//
void board_poweroff(void)
{
	__asm__ volatile ("csrci mstatus, 8");   // interrupts off (MSTATUS_MIE)
	for (;;)
		__asm__ volatile ("wfi");
}
