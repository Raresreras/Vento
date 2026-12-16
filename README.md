# cinciOS

A small bare-metal RISC-V 64 kernel, run on QEMU's `virt` machine.

# How to run

```sh
sudo zypper install qemu-extra   # provides qemu-system-riscv64
make run                         # build and boot; quit with Ctrl-A then X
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
