# t1l-eth-fw - build with ch32fun (no PlatformIO project).
#
#   make                      build for the T1L ETH adapter (10/100 PHY = DP83825I at MDIO address 1)
#   make ETH_PHY_ADDR=n       another address for the 10/100 PHY (the V0 dongle read on 5/12/2026 also has
#                             its DP83822 at 1 and the DP83TD510E at 0: default build)
#   make ETH_PHY_ADDR=-1      no link policy: plain MDIO master for the bench (never on a bridge in service)
#   make flash                build and flash through the USB bootloader (wchisp; plug in holding BOOT)
#   make userflash            same, without BOOT: `mdioctl bootloader` reboots the running firmware
#                             into the bootloader (PORT=/dev/cu.usbmodemXXXX, else $MDIO_PORT or auto)
#   make verify-pioc          check pioc/mdio_master_inc.h against pioc/mdio_master.ASM
#   make clean
#
# Toolchain: RISCV_PREFIX if given, else the WCH GCC that PlatformIO already installed
# (~/.platformio/packages/toolchain-riscv), else a compatible compiler from PATH.

ETH_PHY_ADDR ?= 1

ARCH_FLAGS := -march=rv32imacxw -mabi=ilp32
PIO_RISCV_PREFIX := $(HOME)/.platformio/packages/toolchain-riscv/bin/riscv-wch-elf
PATH_RISCV_PREFIX := $(shell \
	for prefix in riscv-wch-elf riscv-none-embed riscv-none-elf riscv64-unknown-elf riscv32-unknown-elf; do \
		command -v $$prefix-gcc >/dev/null 2>&1 || continue; \
		$$prefix-gcc $(ARCH_FLAGS) -x c -c /dev/null -o /dev/null >/dev/null 2>&1 || continue; \
		printf '%s' $$prefix; break; \
	done)
ifeq ($(origin RISCV_PREFIX),undefined)
ifneq ($(wildcard $(PIO_RISCV_PREFIX)-gcc),)
RISCV_PREFIX := $(PIO_RISCV_PREFIX)
else
RISCV_PREFIX := $(PATH_RISCV_PREFIX)
endif
endif

CC := $(RISCV_PREFIX)-gcc
CXX := $(RISCV_PREFIX)-g++
OBJCOPY := $(RISCV_PREFIX)-objcopy
SIZE := $(RISCV_PREFIX)-size
PYTHON ?= python3
WCHISP ?= wchisp
BOOTLOADER_TIMEOUT ?= 15
BOOTLOADER_COUNT = $(WCHISP) probe 2>&1 | sed -n 's/.*Found \([0-9][0-9]*\) USB device.*/\1/p' | head -1

PROJECT := t1l-eth-fw
CH32FUN := sdk/ch32fun/ch32fun
LINKER_SCRIPT := ldscript/Link_CH32X035_pioc.ld
ifeq ($(ETH_PHY_ADDR),-1)
VARIANT := nopolicy
else
VARIANT := phy$(ETH_PHY_ADDR)
endif
BUILD_DIR := build/$(VARIANT)
TARGET := $(BUILD_DIR)/$(PROJECT)-$(VARIANT)

CODEGEN_FLAGS := $(ARCH_FLAGS) -Os -g -flto -ffunction-sections -fdata-sections \
	-fmessage-length=0 -msmall-data-limit=8 -msave-restore -fsigned-char -fno-common
# CPLUSPLUS: ch32fun's reset handler calls __libc_init_array only when it is defined, and the
# firmware has global objects with constructors (g_usb, g_mdioUsb, g_policy...).
CPPFLAGS := -DCH32X035F8 -DCH32X03X -DCH32X03x -DCH32X035 -DFUNCONF_ENABLE_HPE=1 -DCPLUSPLUS \
	-DETH_PHY_ADDR=$(ETH_PHY_ADDR) \
	-Isrc -Isrc/mdio -Isrc/usb -Isrc/hal -Isrc/util -I$(CH32FUN)
COMMON_FLAGS := $(CODEGEN_FLAGS) -Wall -Wextra -MMD -MP
CFLAGS := $(COMMON_FLAGS) -std=gnu11
CXXFLAGS := $(COMMON_FLAGS) -std=gnu++17 -fno-exceptions -fno-rtti \
	-fno-threadsafe-statics -fno-use-cxa-atexit
LDFLAGS := $(CODEGEN_FLAGS) -static-libgcc -nostdlib \
	-T$(LINKER_SCRIPT) -Wl,--gc-sections -Wl,--print-memory-usage -Wl,-Map=$(TARGET).map
LDLIBS := -lgcc

SOURCES := $(sort $(wildcard src/*.cpp src/*/*.cpp))
OBJECTS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES)) $(BUILD_DIR)/$(CH32FUN)/ch32fun.o
DEPS := $(OBJECTS:.o=.d)

.DEFAULT_GOAL := all
.PHONY: all flash userflash wait-bootloader verify-pioc regenerate-pioc clean check-tools check-submodules

all: $(TARGET).bin

$(OBJECTS): | check-tools check-submodules

$(TARGET).elf: $(OBJECTS) $(LINKER_SCRIPT) | verify-pioc
	@mkdir -p $(@D)
	$(CXX) $(OBJECTS) $(LDFLAGS) $(LDLIBS) -o $@
	$(SIZE) $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/$(CH32FUN)/ch32fun.o: $(CH32FUN)/ch32fun.c src/funconfig.h Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-unused-parameter -c $< -o $@

flash: $(TARGET).bin
	$(WCHISP) flash $<

# Reboot the running firmware into the ROM bootloader, wait for it, flash. Refuses when a
# board is already in its bootloader: it could not tell it apart from the one it reboots.
userflash: $(TARGET).bin
	@n=$$($(BOOTLOADER_COUNT)); \
	if [ -z "$$n" ]; then echo "Could not read the output of '$(WCHISP) probe'." >&2; exit 1; fi; \
	[ "$$n" = 0 ] || { echo "A board is already in its bootloader ($$n found): use make flash, or unplug it." >&2; exit 1; }
	@$(PYTHON) app/mdioctl/mdioctl $(if $(PORT),--port $(PORT)) bootloader
	@$(MAKE) --no-print-directory wait-bootloader
	$(WCHISP) flash $(TARGET).bin

# Poll for the ROM bootloader instead of sleeping and hoping; bounded.
wait-bootloader:
	@printf 'waiting for the ROM bootloader (up to %ss)' '$(BOOTLOADER_TIMEOUT)'
	@i=0; while [ $$i -lt $(BOOTLOADER_TIMEOUT) ]; do \
		n=$$($(BOOTLOADER_COUNT)); \
		if [ "$$n" = 1 ]; then echo " - found"; exit 0; fi; \
		if [ -n "$$n" ] && [ "$$n" -gt 1 ]; then echo " - $$n found" >&2; \
			echo "Several boards in their bootloader; refusing to guess which to flash." >&2; exit 1; fi; \
		printf '.'; sleep 1; i=$$((i+1)); \
	done; \
	echo " - timed out"; \
	echo "The board never entered its bootloader: plug it in while holding BOOT, then make flash." >&2; \
	exit 1

verify-pioc:
	@cd pioc && $(PYTHON) assemble.py mdio_master.ASM

regenerate-pioc:
	@cd pioc && $(PYTHON) assemble.py mdio_master.ASM --write

check-tools:
	@test -n "$(RISCV_PREFIX)" || { echo "No RISC-V toolchain: set RISCV_PREFIX or install PlatformIO's toolchain-riscv." >&2; exit 1; }
	@$(CC) $(ARCH_FLAGS) -x c -c /dev/null -o /dev/null >/dev/null 2>&1 || { \
		echo "$(CC) does not support the WCH rv32imacxw target." >&2; exit 1; }

check-submodules:
	@test -f "$(CH32FUN)/ch32fun.c" || { echo "Missing sdk/ch32fun; run: git submodule update --init" >&2; exit 1; }

clean:
	rm -rf build

-include $(DEPS)
