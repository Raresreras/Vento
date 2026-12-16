# Debugging

## Start

```sh
make debug   # terminal 1: QEMU waits, frozen, for GDB on :1234
make gdb     # terminal 2: attach; breakpoints on _start, kmain, trap_hang
```

## GDB commands

| Command | Does |
|---|---|
| `c` | continue |
| `si` / `ni` | step one instruction (into / over calls) |
| `s` / `n` | step one C line (into / over calls) |
| `finish` | run until current function returns |
| `b kmain` / `b *0x80000010` | breakpoint on symbol / address |
| `info breakpoints`, `delete N` | list / remove breakpoints |
| `bt` | backtrace |
| `info registers` | all registers |
| `p/x $a0` | print a register in hex |
| `x/8i $pc` | disassemble 8 instructions at pc |
| `x/4gx 0x80000000` | dump 4 64-bit words |
| `layout split` | source + asm view (`tui disable` to exit) |
| `q` | quit GDB |

## When the kernel crashes

It stops at `trap_hang`. Then:

| Command | Shows |
|---|---|
| `p/x $mcause` | reason: 2 illegal instr, 5 load fault, 7 store fault |
| `p/x $mepc` | address of the faulting instruction |
| `p/x $mtval` | bad address / instruction |
| `x/i $mepc` | the faulting instruction itself |

## Other

```sh
make dump    # disassembly to build/kernel.asm (needs: sudo zypper install llvm23)
make check   # list missing tools
```

QEMU starts at `0x1000` (its built-in reset code), then jumps to `_start` at `0x80000000`.
Quit QEMU: Ctrl-A then X.
