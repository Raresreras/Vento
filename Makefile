# =============================================================================
#  cinciOS - build / run / debug a bare-metal RISC-V 64 kernel under QEMU
# =============================================================================
#
#   make            build build/kernel.elf
#   make run        boot it in QEMU     (quit: Ctrl-A then X)
#   make debug      boot it frozen, waiting for GDB on :1234
#   make gdb        (2nd terminal) attach GDB to the waiting QEMU
#   make dump       disassemble the kernel into build/kernel.asm
#   make clean      delete build/
#
#   Use GCC instead of clang:  make TOOLCHAIN=gcc
# =============================================================================

TOOLCHAIN ?= llvm

# -- Toolchain ---------------------------------------------------------------
ifeq ($(TOOLCHAIN),llvm)
  # clang is a cross compiler by design: --target picks the architecture.
  CC      := clang --target=riscv64-unknown-elf
  LD      := ld.lld
  OBJDUMP := llvm-objdump
  LDEXTRA :=
else
  # openSUSE packages: cross-riscv64-elf-gcc15 + cross-riscv64-binutils
  CROSS   ?= riscv64-elf-
  CC      := $(CROSS)gcc
  LD      := $(CROSS)ld
  OBJDUMP := $(CROSS)objdump
  LDEXTRA := --no-warn-rwx-segments   # silence a harmless GNU ld warning
endif

QEMU    := qemu-system-riscv64
GDB     ?= gdb
GDBPORT ?= 1234

# -- Flags -------------------------------------------------------------------
#   -march=rv64imac   base integer + Multiply + Atomics + Compressed.
#                     No F/D (floating point): the FPU is off at reset, so any
#                     FP instruction would trap. Keep the compiler from emitting them.
#   -mabi=lp64        64-bit longs/pointers, soft-float calling convention.
#   -mcmodel=medany   code may live at any address (we're at 0x80000000;
#                     the default "medlow" model only reaches the low 2 GiB).
#   -ffreestanding    no hosted libc; don't assume main(), printf, etc. exist.
#   -nostdlib         don't link libc / crt0 startup files.
#   -fno-pic          plain absolute code, no position-independent tricks.
#   -g -O0            full debug info, no optimisation: GDB maps 1:1 to source.
ARCHFLAGS := -march=rv64imac -mabi=lp64 -mcmodel=medany

CFLAGS  := $(ARCHFLAGS) -Iinclude -Iplatform -ffreestanding -nostdlib -fno-pic -fno-stack-protector \
           -g -O0 -Wall -Wextra -std=c11
ASFLAGS := $(ARCHFLAGS) -Iinclude -Iplatform -g
LDFLAGS := -nostdlib -T linker.ld $(LDEXTRA)

# -- Files -------------------------------------------------------------------
#   Sources are picked up recursively from these dirs. arch/ comes first so
#   boot.S (_start) is the first object handed to the linker.
#   Objects mirror the source tree: kernel/main.c -> build/kernel/main.c.o
ARCH    ?= riscv
SRCDIRS := arch/$(ARCH) kernel drivers
BUILD := build
SRCS  := $(foreach d,$(SRCDIRS),$(sort $(shell find $(d) -name '*.S' -o -name '*.c' 2>/dev/null)))
OBJS  := $(patsubst %,$(BUILD)/%.o,$(SRCS))
DEPS  := $(OBJS:.o=.d)
KERNEL := $(BUILD)/kernel.elf

# -- QEMU --------------------------------------------------------------------
#   -machine virt   generic RISC-V board (UART @0x10000000, RAM @0x80000000)
#   -bios none      no firmware (OpenSBI): QEMU jumps straight to our code in M-mode
#   -m 128M         RAM size
#   -smp 1          one hart (core)
#   -nographic      no window; UART is wired to this terminal
#   -kernel         ELF to load
QEMUFLAGS := -machine virt -bios none -m 128M -smp 1 -nographic -kernel $(KERNEL)

# -- Rules -------------------------------------------------------------------
.PHONY: all run debug gdb dump clean check

all: $(KERNEL)

$(KERNEL): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "  built $@"

# -MMD -MP writes .d files so editing a header rebuilds the right objects.
$(BUILD)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -MMD -MP -c $< -o $@

run: $(KERNEL)
	$(QEMU) $(QEMUFLAGS)

# -s = -gdb tcp::1234 ; -S = freeze CPU at start until GDB says "continue"
debug: $(KERNEL)
	@echo "QEMU waiting for GDB on :$(GDBPORT) -- run 'make gdb' in another terminal"
	$(QEMU) $(QEMUFLAGS) -S -gdb tcp::$(GDBPORT)

gdb: $(KERNEL)
	$(GDB) -q -x debug.gdb

dump: $(KERNEL)
	$(OBJDUMP) -d -S $(KERNEL) > $(BUILD)/kernel.asm
	@echo "  wrote $(BUILD)/kernel.asm"

# Report which tools are present.
check:
	@for t in $(firstword $(CC)) $(LD) $(QEMU) $(GDB) $(OBJDUMP); do \
	  if command -v $$t >/dev/null 2>&1; then echo "  ok       $$t"; \
	  else echo "  MISSING  $$t"; fi; done

clean:
	rm -rf $(BUILD)

-include $(DEPS)
