# ===========================
# Programs
# ===========================

ASM = nasm
CC = i386-elf-gcc
LD = i386-elf-ld

# ===========================
# Directories
# ===========================

SRC = src
BUILD = build

# ===========================
# Flags
# ===========================

CFLAGS = -ffreestanding -m32 -mgeneral-regs-only
LDFLAGS = -Ttext 0x1000 --oformat binary

# ===========================
# Find all C++ source files
# ===========================

CPP_SOURCES := $(shell find $(SRC) -name "*.cpp")
CPP_OBJECTS := $(patsubst $(SRC)/%.cpp,$(BUILD)/%.o,$(CPP_SOURCES))

# ===========================
# Default Target
# ===========================

all: OS.bin

# ===========================
# Build directory
# ===========================

$(BUILD):
	mkdir -p $(BUILD)

# ===========================
# Bootloader
# ===========================

boot.bin: $(SRC)/boot.asm | $(BUILD)
	$(ASM) -f bin $(SRC)/boot.asm -o boot.bin

# ===========================
# Kernel Entry
# ===========================

$(BUILD)/kernel_entry.o: $(SRC)/kernel_entry.asm | $(BUILD)
	$(ASM) -f elf $(SRC)/kernel_entry.asm -o $(BUILD)/kernel_entry.o

# ===========================
# Compile C++ Sources
# ===========================

$(BUILD)/%.o: $(SRC)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# ===========================
# Link Kernel
# ===========================

$(BUILD)/full_kernel.bin: $(BUILD)/kernel_entry.o $(CPP_OBJECTS)
	$(LD) $(LDFLAGS) $(BUILD)/kernel_entry.o $(CPP_OBJECTS) -o $(BUILD)/full_kernel.bin

# ===========================
# Zero Padding
# ===========================

zeroes.bin: $(SRC)/disk_fix.asm | $(BUILD)
	$(ASM) -f bin $(SRC)/disk_fix.asm -o zeroes.bin

# ===========================
# Final OS Image
# ===========================

OS.bin: boot.bin $(BUILD)/full_kernel.bin zeroes.bin
	cat boot.bin $(BUILD)/full_kernel.bin zeroes.bin > OS.bin

# ===========================
# Run
# ===========================

run: OS.bin
	qemu-system-i386 -drive format=raw,file=OS.bin

# ===========================
# Clean
# ===========================

clean:
	rm -rf $(BUILD)
	rm -f boot.bin
	rm -f zeroes.bin
	rm -f OS.bin

# ===========================
# Phony Targets
# ===========================

.PHONY: all run clean
