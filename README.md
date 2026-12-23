# cinciOS

A small bare-metal RISC-V kernel. It runs on QEMU's `virt` machine (RV64 or RV32), and an ESP32-C3 port is in progress.

# Future features

- [ ] Qemu complete trap handler
- [ ] ESP32C3 complete trap handler
- [x] RV32 compatible
- [ ] Load from flash
- [x] ESP32-C3 test
- [ ] Scheduler

# How to run

The board is chosen with `PLATFORM` (default `qemu`). Each platform and register width builds into its own folder under `build/`.

## QEMU

```sh
make                 build build/qemu-rv64/kernel.elf
make XLEN=32         build a 32-bit kernel (build/qemu-rv32/; needs RV32 support in platform/qemu/*.S first)
make run             boot it in QEMU     (quit: Ctrl-A then X)
make debug           boot it frozen, waiting for GDB on :1234
make gdb             (2nd terminal) attach GDB to the waiting QEMU
```

## ESP32-C3

Add `PLATFORM=esp32c3` to every command (or `export PLATFORM=esp32c3`).

```sh
make PLATFORM=esp32c3            build build/esp32c3-rv32/kernel.elf and kernel.bin
make PLATFORM=esp32c3 flash      write kernel.bin to flash offset 0x0 (PORT=/dev/ttyACM0)
make PLATFORM=esp32c3 monitor    open the serial console (picocom, BAUD=115200)
make PLATFORM=esp32c3 debug      start OpenOCD on the chip's built-in USB-JTAG
make PLATFORM=esp32c3 gdb        (2nd terminal) attach GDB to OpenOCD on :3333
```

The ESP32-C3 ROM can't boot an ELF, so `kernel.bin` is made with `esptool elf2image`. Its segments are loaded straight into internal RAM, with no second-stage bootloader.

## Any platform

```sh
make dump            disassemble the kernel into <build dir>/kernel.asm
make check           list the tools this platform needs and which are missing
make clean           delete build/
```

## Tools

| Platform | Needs |
|---|---|
| all | `clang` + `ld.lld` + `llvm-objdump` (or `make TOOLCHAIN=gcc` with `riscv64-elf-gcc`), `gdb` |
| qemu | `qemu-system-riscv64` / `qemu-system-riscv32` |
| esp32c3 | `esptool` (`pip install esptool`), Espressif's `openocd-esp32` for debugging, `picocom` (or set `SERIAL=...`) |

Settings you can override on the command line: `TOOLCHAIN`, `XLEN` (qemu only), `PORT`, `BAUD`, `SERIAL`, `ESPTOOL`, `OPENOCD`, `GDB`, `GDBPORT`.

# Layout

Each board has its own boot, trap and console code; only `kernel/` and the headers in `include/` are shared. The Makefile picks the files for `PLATFORM`.

| Path | Used by | Purpose |
|---|---|---|
| `kernel/main.c` | all | `kmain`: sets up traps, prints, echoes input until `q`, then calls `board_poweroff()` |
| `kernel/trap.c` | all | `trap_handler`: handles exceptions, passes interrupts to the board |
| `include/board.h` | all | what the kernel needs from a board (`board_poweroff`, `board_irq_dispatch`) |
| `include/drivers/uart.h` | all | console interface (`uart_putc`, `uart_puts`, `uart_getc`...) each board implements |
| `include/arch/riscv/` | all | `csr.h` (CSR access macros and bits), `trap.h` (`trapframe_t`, `reg_t`, MMIO helpers) |
| `drivers/uart.c` | qemu | NS16550 UART driver (a common chip, not tied to QEMU) |
| `platform/qemu/` | qemu | boot, RV64 trap entry, CLINT/PLIC trap handling, power-off, memory layout (see its [README](platform/qemu/README.md)) |
| `platform/esp32c3/` | esp32c3 | boot, RV32 vectored traps, UART0 + USB console, watchdogs, memory layout (see its [README](platform/esp32c3/README.md)) |
| `debug.gdb` | all | breakpoints used by `make gdb` (the Makefile passes the architecture, ELF and port) |

To add a board: create `platform/<board>/` with `boot.S`, `trap.S`, `trap.c`, `board.c`, `platform.h`, `linker.ld` and a UART driver: its own in `platform/<board>/drivers/`, or a shared one from `drivers/`. Then add a block for it at the top of the Makefile.

On QEMU the kernel runs in M-mode with no firmware (`-bios none`). Debugging: see [DEBUGGING.md](DEBUGGING.md).
