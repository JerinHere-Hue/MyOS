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
VM = vm

# ===========================
# Disk image settings
# ===========================

HDD_SIZE = 50M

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

all: $(BUILD)/OS.bin

# ===========================
# Build directory
# ===========================

$(BUILD):
	mkdir -p $(BUILD)

# ===========================
# Bootloader
# ===========================

$(BUILD)/boot.bin: $(SRC)/boot.asm | $(BUILD)
	$(ASM) -f bin $(SRC)/boot.asm -o $(BUILD)/boot.bin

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

$(BUILD)/zeroes.bin: $(SRC)/disk_fix.asm | $(BUILD)
	$(ASM) -f bin $(SRC)/disk_fix.asm -o $(BUILD)/zeroes.bin

# ===========================
# Final OS Image
# ===========================

$(BUILD)/OS.bin: $(BUILD)/boot.bin $(BUILD)/full_kernel.bin $(BUILD)/zeroes.bin
	cat $(BUILD)/boot.bin $(BUILD)/full_kernel.bin $(BUILD)/zeroes.bin > $(BUILD)/OS.bin

# ===========================
# Hard Disk Image
# ===========================
# Creates a 50MB disk only if it doesn't already exist, so rebuilding
# never wipes any filesystem data written to it later. Every rebuild
# just re-patches the small boot/kernel region at the start of the disk.

$(VM):
	mkdir -p $(VM)

$(VM)/hdd.img: $(BUILD)/OS.bin | $(VM)
	@if [ ! -f $(VM)/hdd.img ]; then \
		qemu-img create -f raw $(VM)/hdd.img $(HDD_SIZE); \
	fi
	dd if=$(BUILD)/OS.bin of=$(VM)/hdd.img conv=notrunc

# ===========================
# Run
# ===========================

run: $(VM)/hdd.img
	qemu-system-i386 -drive format=raw,file=$(VM)/hdd.img,if=ide

run-raw: $(BUILD)/OS.bin
	qemu-system-i386 -drive format=raw,file=$(BUILD)/OS.bin

# ===========================
# Clean
# ===========================
# Note: this deliberately does NOT remove vm/hdd.img — that's your
# persistent disk, and once files exist on it, cleaning your build
# shouldn't destroy them. Use `make clean-hdd` to wipe it on purpose.

clean:
	rm -rf $(BUILD)

clean-hdd:
	rm -f $(VM)/hdd.img

# ===========================
# Phony Targets
# ===========================

.PHONY: all run run-raw clean clean-hdd
