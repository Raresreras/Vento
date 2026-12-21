# cinciOS

A small bare-metal RISC-V 64 kernel, run on QEMU's `virt` machine.

# Future features

[x] Complete trap handler
[] RV32 compatible
[] Load from flash
[] ESP32-C3 test
[] Scheduler

# How to run

```sh
make            build build/kernel.elf
make run        boot it in QEMU     (quit: Ctrl-A then X)
make debug      boot it frozen, waiting for GDB on :1234
make gdb        (2nd terminal) attach GDB to the waiting QEMU
make dump       disassemble the kernel into build/kernel.asm
make clean      delete build/
```

Needs `clang` + `ld.lld` (or `make TOOLCHAIN=gcc` with `riscv64-elf-gcc`). Check tools with `make check`.

# Layout

| File | Purpose |
|---|---|
| `src/boot.S` | entry at `0x80000000`: parks extra harts, sets trap vector, stack, zeroes `.bss`, calls `kmain` |
| `src/main.c` | `kmain`: prints over UART (`0x10000000`), then powers off |
| `linker.ld` | memory layout (RAM starts at `0x80000000`) |
| `debug.gdb` | GDB setup used by `make gdb` |

Runs in M-mode with no firmware (`-bios none`). Debugging: see [DEBUGGING.md](DEBUGGING.md).
