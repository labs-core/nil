# Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
# SPDX-License-Identifier: AGPL-3.0-or-later
# === Paths ===
CODE_DIR := ../code
INC_DIR := ../include
BUILD_DIR := .
OBJ_DIR := $(BUILD_DIR)/objects
IMAGE_DIR := $(BUILD_DIR)/images
TOOLS_DIR := $(BUILD_DIR)/tools

LINKER_DESCRIPTOR := $(BUILD_DIR)/linker/RP2040.ld

# === Toolchain ===
CC := clang
LD := ld.lld
OBJCOPY := llvm-objcopy
OBJDUMP := llvm-objdump
GDB := arm-none-eabi-gdb
PYTHON := python3

ifeq ($(OS),Windows_NT)
  PYTHON := python
  MKDIR_P = $(PYTHON) -c "import os,sys; [os.makedirs(p, exist_ok=True) for p in sys.argv[1:]]"
  RM_RF   = $(PYTHON) -c "import shutil,sys; [shutil.rmtree(p, ignore_errors=True) for p in sys.argv[1:]]"
else
  MKDIR_P = mkdir -p
  RM_RF   = rm -rf
endif

# === Target names ===
EXEC := NIL
ELF := $(IMAGE_DIR)/$(EXEC).elf
BIN := $(IMAGE_DIR)/$(EXEC).bin
UF2 := $(IMAGE_DIR)/$(EXEC).uf2
DUMP := $(IMAGE_DIR)/$(EXEC).dump
MAP := $(IMAGE_DIR)/$(EXEC).map

# === Stage-2 Bootloader Intermediates ===
BOOT2_SRC := $(CODE_DIR)/hal/boot/boot2.S
BOOT2_OBJ := $(OBJ_DIR)/hal/boot/boot2.o
BOOT2_ELF := $(OBJ_DIR)/hal/boot/boot2.elf
BOOT2_BIN := $(OBJ_DIR)/hal/boot/boot2.bin
BOOT2_PAD_S := $(OBJ_DIR)/hal/boot/boot2_padded.S
BOOT2_PAD_O := $(OBJ_DIR)/hal/boot/boot2_padded.o

# === Find sources (portable recursive wildcard) ===
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
SRCS_C := $(call rwildcard,$(CODE_DIR),*.c)
SRCS_S := $(filter-out $(BOOT2_SRC),$(call rwildcard,$(CODE_DIR),*.S))

# === Generate object files in OBJ_DIR (mirroring src paths) ===
OBJS := $(BOOT2_PAD_O)
OBJS += $(patsubst $(CODE_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS_C))
OBJS += $(patsubst $(CODE_DIR)/%.S,$(OBJ_DIR)/%.o,$(SRCS_S))
DEPS := $(patsubst $(CODE_DIR)/%.c,$(OBJ_DIR)/%.d,$(SRCS_C)) \
        $(patsubst $(CODE_DIR)/%.S,$(OBJ_DIR)/%.d,$(SRCS_S)) \
        $(BOOT2_OBJ:.o=.d)

# === Compiler and Linker Flags ===
CFLAGS := -Wall -Wextra -Werror \
          -target arm-none-eabi -mcpu=cortex-m0plus -mthumb \
          -O2 -std=c11 \
          -nostdlib -ffunction-sections -fdata-sections \
          -I$(CODE_DIR) -I$(INC_DIR) \
          -Waddress -Warray-bounds -Wcast-align -Wconversion \
          -Wfloat-equal -Wformat -Wimplicit-function-declaration \
          -Wmissing-prototypes -Wnull-dereference -Wshadow \
          -Wsign-compare -Wstrict-aliasing -Wuninitialized \
          -Wunused-variable -MMD -MP -g

LDFLAGS := -T $(LINKER_DESCRIPTOR) -nostdlib --gc-sections -Map=$(MAP)

# === Rules ===

all: $(ELF) $(BIN) $(UF2) $(DUMP)

$(ELF): $(OBJS) $(LINKER_DESCRIPTOR)
	@$(MKDIR_P) $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(BIN): $(ELF)
	@$(MKDIR_P) $(dir $@)
	$(OBJCOPY) -O binary $< $@

$(UF2): $(BIN)
	@$(MKDIR_P) $(dir $@)
	$(PYTHON) $(TOOLS_DIR)/bin2uf2.py $< $@

$(DUMP): $(ELF)
	@$(MKDIR_P) $(dir $@)
	$(OBJDUMP) -d $< > $@

# Build and checksum RP2040 stage-2 bootloader (256 bytes with CRC-32/MPEG-2)
$(BOOT2_OBJ): $(BOOT2_SRC)
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BOOT2_ELF): $(BOOT2_OBJ)
	@$(MKDIR_P) $(dir $@)
	$(LD) -nostdlib --entry=boot2_ -o $@ $<

$(BOOT2_BIN): $(BOOT2_ELF)
	@$(MKDIR_P) $(dir $@)
	$(OBJCOPY) -O binary $< $@

$(BOOT2_PAD_S): $(BOOT2_BIN)
	@$(MKDIR_P) $(dir $@)
	$(PYTHON) $(TOOLS_DIR)/pad_checksum.py $< $@

$(BOOT2_PAD_O): $(BOOT2_PAD_S)
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile C sources
$(OBJ_DIR)/%.o: $(CODE_DIR)/%.c
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile ASM sources
$(OBJ_DIR)/%.o: $(CODE_DIR)/%.S
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# === OpenOCD Configuration (SWD via CMSIS-DAP / Picoprobe) ===
OCDCFG := -f interface/cmsis-dap.cfg \
          -f target/rp2040.cfg \
          -c "adapter speed 5000"

# === Flash via USB UF2 (RPI-RP2) ===
flash_uf2: $(UF2)
	$(PYTHON) $(TOOLS_DIR)/flash_uf2.py $<

# === Flash via OpenOCD (SWD) ===
flash: $(ELF)
	openocd $(OCDCFG) -c "program $(ELF) verify reset exit"

flash_bin: $(BIN)
	openocd $(OCDCFG) -c "program $(BIN) 0x10000000 verify reset exit"

# === GDB Debug ===
debug:
	openocd $(OCDCFG)

gdb:
	$(GDB) --eval-command="target remote localhost:3333" $(ELF)

gdbtui:
	$(GDB) -tui --eval-command="target remote localhost:3333" $(ELF)

# === Static Analysis ===
HEADERS := $(call rwildcard,$(CODE_DIR),*.h) $(call rwildcard,$(INC_DIR),*.h)

cppcheck:
	cppcheck --force -q --check-level=exhaustive --enable=all $(SRCS_C) $(HEADERS) -I$(CODE_DIR) -I$(INC_DIR) --xml 2> cppcheck_report.xml

# === Code formatting with uncrustify ===
CRUST := $(patsubst ../%, ../%.uncrustify, $(SRCS_C)) \
         $(patsubst ../%, ../%.uncrustify, $(HEADERS))

uncrustify: $(CRUST)

../%.uncrustify: ../%.c
	uncrustify -c $(CODE_DIR)/.uncrustify.cfg -f $< > $@

../%.uncrustify: ../%.h
	uncrustify -c $(CODE_DIR)/.uncrustify.cfg -f $< > $@

# === Clean ===
clean:
	$(RM_RF) $(IMAGE_DIR) $(OBJ_DIR)

.PHONY: all clean flash flash_bin flash_uf2 gdb gdbtui uncrustify cppcheck debug

-include $(DEPS)
