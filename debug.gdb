# debug.gdb - loaded by `make gdb` (gdb -x debug.gdb).
# Assumes QEMU is already waiting via `make debug`.

set architecture riscv:rv64
set confirm off
set pagination off
set disassemble-next-line auto

file build/kernel.elf
target remote localhost:1234

# Useful stops. CPU is frozen at the reset vector (0x1000) right now.
break _start
break kmain
break trap_hang

# Show source + registers side by side:  `layout split` / `layout regs`
# Step one asm instruction:              `si`
# Inspect a CSR:                         `p/x $mcause`, `p/x $mepc`
echo \n[cinciOS] connected. Type 'c' to run to _start.\n
