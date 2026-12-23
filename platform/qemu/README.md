# QEMU platform

QEMU's `virt` machine, RV64, run with no firmware (`-bios none`). Build with `make` (or `make PLATFORM=qemu`). These files, the NS16550 driver in `drivers/uart.c` and the shared `kernel/` are compiled.

| File | What it is |
|---|---|
| `boot.S` | `_start` at `0x80000000`: parks every hart except 0, sets an early trap vector, the stack, zeroes `.bss`, calls `kmain`. |
| `trap.S` | Trap entry/exit (RV64): saves registers into a `trapframe_t`, calls `trap_handler`, and returns with `mret`. |
| `trap.c` | `trap_init` and `board_irq_dispatch`: CLINT timer tick, software interrupts, PLIC external interrupts (UART). Exceptions are handled in `kernel/trap.c`. |
| `board.c` | `board_poweroff`: makes QEMU exit through its `sifive_test` device. |
| `platform.h` | Device addresses: power-off device, NS16550 UART, CLINT, PLIC. |
| `linker.ld` | Memory layout: everything in RAM from `0x80000000`, 16 KiB stack after `.bss`. |
