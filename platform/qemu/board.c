// board.c - QEMU virt board functions used by the shared kernel code.

#include <stdint.h>
#include "platform.h"
#include "board.h"

// Writing SYSCTL_POWEROFF to QEMU's "sifive_test" device makes QEMU exit.
void board_poweroff(void)
{
	*(volatile uint32_t *)SYSCTL_BASE = SYSCTL_POWEROFF;
	for (;;)
		;
}
