# ESP32-C3 platform

Build with `make PLATFORM=esp32c3`. Only these files (including `drivers/`) and the shared `kernel/` are compiled.

| File | What it is |
|---|---|
| `boot.S` | `_start`: first code after the ROM bootloader. Sets an early trap table, the stack, zeroes `.bss`, turns off the watchdogs, calls `kmain`. |
| `trap.S` | Trap entry/exit (RV32). A 256-byte-aligned table of 32 jumps (the C3 only does vectored traps) leading to one routine that saves registers, calls `trap_handler`, and returns with `mret`. |
| `trap.c` | `trap_init` (points `mtvec` at the table) and `board_irq_dispatch`. No interrupts are enabled yet; exceptions are handled in `kernel/trap.c`. |
| `drivers/uart.c` | The `include/drivers/uart.h` functions: output goes to both UART0 and the built-in USB-Serial-JTAG, input comes from either. |
| `board.c` | `esp32c3_early_init` (watchdogs off) and `board_poweroff` (halts; there's no power switch). |
| `platform.h` | Register addresses: UART0, USB-Serial-JTAG, watchdogs, system timer. |
| `linker.ld` | Memory layout: code in IRAM at `0x40380000`, data and stack in DRAM at `0x3FC90000`. |
