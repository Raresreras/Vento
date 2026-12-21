# =============================================================================
#  cinciOS - build / run / debug a bare-metal RISC-V kernel
# =============================================================================
#
#   Pick the board with PLATFORM (default: qemu):
#
#   make                      build build/qemu-rv64/kernel.elf (QEMU virt)
#   make XLEN=32              same, but RV32 (QEMU virt has both)
#   make PLATFORM=esp32c3     build build/esp32c3-rv32/kernel.elf + kernel.bin
#
#   QEMU:
#     make run                boot it in QEMU     (quit: Ctrl-A then X)
#     make debug              boot it frozen, waiting for GDB on :1234
#     make gdb                (2nd terminal) attach GDB to the waiting QEMU
#
#   ESP32-C3 (add PLATFORM=esp32c3; serial port: PORT=/dev/ttyACM0):
#     make flash              write kernel.bin to flash offset 0x0
#     make monitor            open the serial console
#     make debug              start OpenOCD on the built-in USB-JTAG
#     make gdb                (2nd terminal) attach GDB to OpenOCD on :3333
#
#   Any platform:
#     make dump               disassemble the kernel into the build dir's kernel.asm
#     make check              list missing tools
#     make clean              delete build/
#
#   Use GCC instead of clang:  make TOOLCHAIN=gcc
# =============================================================================

PLATFORM  ?= qemu
TOOLCHAIN ?= llvm

# -- Platform ----------------------------------------------------------------
#   Everything that differs between boards lives in this block.
#   XLEN         register width: 32 or 64
#   ISA / ABI    -march / -mabi for that chip
#   LDSCRIPT     memory layout (where code, data and the stack go)
#   SRCDIRS      this board's code. kernel/ (shared) is added to every board.
ifeq ($(PLATFORM),qemu)
  XLEN     ?= 64
  ifeq ($(XLEN),64)
    ISA    := rv64imac_zicsr_zifencei
    ABI    := lp64
  else ifeq ($(XLEN),32)
    ISA    := rv32imac_zicsr_zifencei
    ABI    := ilp32
  else
    $(error XLEN must be 32 or 64, got '$(XLEN)')
  endif
  LDSCRIPT := platform/qemu/linker.ld
  # Its boot, trap and board code, plus the NS16550 UART driver. The assembly
  # is 64-bit only for now, so XLEN=32 fails until platform/qemu/*.S handle RV32.
  SRCDIRS  := platform/qemu drivers
  GDBPORT  ?= 1234

else ifeq ($(PLATFORM),esp32c3)
  # Single-core RV32IMC: no atomics (A), no floating point (F/D).
  override XLEN := 32
  ISA      := rv32imc_zicsr_zifencei
  ABI      := ilp32
  LDSCRIPT := platform/esp32c3/linker.ld
  # Its boot, trap, console and board code. Shared with QEMU: only kernel/
  # and the headers in include/.
  SRCDIRS  := platform/esp32c3
  GDBPORT  ?= 3333

else
  $(error Unknown PLATFORM '$(PLATFORM)': use qemu or esp32c3)
endif

# -- Toolchain ---------------------------------------------------------------
ifeq ($(TOOLCHAIN),llvm)
  # clang is a cross compiler by design: --target picks the architecture.
  CC      := clang --target=riscv$(XLEN)-unknown-elf
  LD      := ld.lld
  OBJDUMP := llvm-objdump
  LDEXTRA :=
else
  # openSUSE packages: cross-riscv64-elf-gcc15 + cross-riscv64-binutils.
  # riscv64-elf-gcc also builds RV32 code when given -march/-mabi; its ld
  # just needs to be told to emit a 32-bit ELF (-m elf32lriscv).
  CROSS   ?= riscv64-elf-
  CC      := $(CROSS)gcc
  LD      := $(CROSS)ld
  OBJDUMP := $(CROSS)objdump
  LDEXTRA := -m elf$(XLEN)lriscv --no-warn-rwx-segments
endif

GDB     ?= gdb
# ESP32-C3 only:
#   ESPTOOL   converts the ELF to a flash image and flashes it (older releases: esptool.py)
#   OPENOCD   must be Espressif's openocd-esp32; GDB talks to it on :3333
#   PORT      the board's serial port
#   SERIAL    the serial terminal `make monitor` opens
ESPTOOL ?= esptool
OPENOCD ?= openocd
PORT    ?= /dev/ttyACM0
BAUD    ?= 115200
SERIAL  ?= picocom -b $(BAUD) $(PORT)

# -- Flags -------------------------------------------------------------------
#   -march=$(ISA)     instruction set extensions the chip has. No F/D
#                     (floating point) anywhere: keep the compiler from emitting them.
#   -mabi=$(ABI)      lp64 / ilp32 = 64 / 32-bit pointers, soft-float calling convention.
#   -mcmodel=medany   code may live at any address (QEMU puts us at 0x80000000;
#                     the default "medlow" model only reaches the low 2 GiB).
#   -D PLATFORM_*     lets C/asm code do `#ifdef PLATFORM_ESP32C3`.
#   -Iplatform/$(PLATFORM)  so `#include "platform.h"` gets this board's one.
#   -ffreestanding    no hosted libc; don't assume main(), printf, etc. exist.
#   -nostdlib         don't link libc / crt0 startup files.
#   -fno-pic          plain absolute code, no position-independent tricks.
#   -g -O0            full debug info, no optimisation: GDB maps 1:1 to source.
PLATFORM_DEF := PLATFORM_$(shell echo $(PLATFORM) | tr a-z A-Z)
ARCHFLAGS := -march=$(ISA) -mabi=$(ABI) -mcmodel=medany
INCLUDES  := -Iinclude -Iplatform -Iplatform/$(PLATFORM) -D$(PLATFORM_DEF)

CFLAGS  := $(ARCHFLAGS) $(INCLUDES) -ffreestanding -nostdlib -fno-pic -fno-stack-protector \
           -g -O0 -Wall -Wextra -std=c11
ASFLAGS := $(ARCHFLAGS) $(INCLUDES) -g
LDFLAGS := -nostdlib -T $(LDSCRIPT) $(LDEXTRA)

# -- Files -------------------------------------------------------------------
#   Sources are picked up recursively from the platform's SRCDIRS plus the
#   shared kernel/. Link order doesn't matter: each linker script puts
#   .text.boot (_start) first.
#   Each platform + width builds into its own dir so objects never mix:
#   kernel/main.c -> build/qemu-rv64/kernel/main.c.o
SRCDIRS += kernel
BUILD   := build/$(PLATFORM)-rv$(XLEN)
SRCS    := $(foreach d,$(SRCDIRS),$(sort $(shell find $(d) -name '*.S' -o -name '*.c' 2>/dev/null)))
OBJS    := $(patsubst %,$(BUILD)/%.o,$(SRCS))
DEPS    := $(OBJS:.o=.d)
KERNEL  := $(BUILD)/kernel.elf
IMAGE   := $(BUILD)/kernel.bin

# -- QEMU --------------------------------------------------------------------
#   -machine virt   generic RISC-V board (UART @0x10000000, RAM @0x80000000)
#   -bios none      no firmware (OpenSBI): QEMU jumps straight to our code in M-mode
#   -m 128M         RAM size
#   -smp 1          one hart (core)
#   -nographic      no window; UART is wired to this terminal
#   -kernel         ELF to load
QEMU      := qemu-system-riscv$(XLEN)
QEMUFLAGS := -machine virt -bios none -m 128M -smp 1 -nographic -kernel $(KERNEL)

# -- Rules -------------------------------------------------------------------
.PHONY: all run debug gdb flash monitor dump clean check qemu-only esp32c3-only

ifeq ($(PLATFORM),esp32c3)
all: $(IMAGE)
else
all: $(KERNEL)
endif

$(KERNEL): $(OBJS) $(LDSCRIPT)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "  built $@"

# The ESP32-C3 ROM bootloader can't load an ELF: it wants Espressif's image
# format. With every segment in IRAM/DRAM, the ROM loads it straight from
# flash offset 0x0, with no second-stage bootloader. DIO is the flash mode
# every C3 board supports. (esptool v5 option names; v4 used underscores.)
$(IMAGE): $(KERNEL)
	$(ESPTOOL) --chip esp32c3 elf2image --flash-mode dio -o $@ $<
	@echo "  built $@"

# No rule makes a linker script: if it's missing, say so clearly.
$(LDSCRIPT):
	@echo "error: $@ does not exist yet (memory layout for PLATFORM=$(PLATFORM))" >&2
	@exit 1

# -MMD -MP writes .d files so editing a header rebuilds the right objects.
$(BUILD)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -MMD -MP -c $< -o $@

# Stop with a message when a target is used on the wrong platform.
qemu-only:
	@if [ "$(PLATFORM)" != qemu ]; then \
	  echo "error: 'make $(MAKECMDGOALS)' is for PLATFORM=qemu only" >&2; exit 1; fi
esp32c3-only:
	@if [ "$(PLATFORM)" != esp32c3 ]; then \
	  echo "error: 'make $(MAKECMDGOALS)' is for PLATFORM=esp32c3 only" >&2; exit 1; fi

run: qemu-only $(KERNEL)
	$(QEMU) $(QEMUFLAGS)

ifeq ($(PLATFORM),esp32c3)
# Built-in USB-Serial-JTAG; board config ships with Espressif's openocd-esp32.
debug: $(KERNEL)
	@echo "OpenOCD waiting for GDB on :$(GDBPORT) -- run 'make gdb PLATFORM=esp32c3' in another terminal"
	$(OPENOCD) -f board/esp32c3-builtin.cfg
else
# -s = -gdb tcp::1234 ; -S = freeze CPU at start until GDB says "continue"
debug: $(KERNEL)
	@echo "QEMU waiting for GDB on :$(GDBPORT) -- run 'make gdb' in another terminal"
	$(QEMU) $(QEMUFLAGS) -S -gdb tcp::$(GDBPORT)
endif

# Architecture, ELF and port come from here; debug.gdb holds the rest.
gdb: $(KERNEL)
	$(GDB) -q -ex "set architecture riscv:rv$(XLEN)" -ex "file $(KERNEL)" \
	       -ex "target remote localhost:$(GDBPORT)" -x debug.gdb

flash: esp32c3-only $(IMAGE)
	$(ESPTOOL) --chip esp32c3 -p $(PORT) write-flash 0x0 $(IMAGE)

monitor: esp32c3-only
	$(SERIAL)

dump: $(KERNEL)
	$(OBJDUMP) -d -S $(KERNEL) > $(BUILD)/kernel.asm
	@echo "  wrote $(BUILD)/kernel.asm"

# Report which tools this platform needs and which are present.
ifeq ($(PLATFORM),esp32c3)
TOOLS := $(firstword $(CC)) $(LD) $(GDB) $(OBJDUMP) $(ESPTOOL) $(OPENOCD) $(firstword $(SERIAL))
else
TOOLS := $(firstword $(CC)) $(LD) $(QEMU) $(GDB) $(OBJDUMP)
endif
check:
	@for t in $(TOOLS); do \
	  if command -v $$t >/dev/null 2>&1; then echo "  ok       $$t"; \
	  else echo "  MISSING  $$t"; fi; done

clean:
	rm -rf build

-include $(DEPS)
