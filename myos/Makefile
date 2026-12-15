# MyOS Build System
# Target: x86_64 (UEFI + BIOS via Limine)

# Toolchain
CC = x86_64-elf-gcc
LD = x86_64-elf-ld
AS = nasm
OBJCOPY = x86_64-elf-objcopy
AR = x86_64-elf-ar
SIZE = x86_64-elf-size

# Directories
BUILD_DIR = build
KERNEL_DIR = kernel
BOOT_DIR = boot
LIB_DIR = lib
FS_DIR = fs
MM_DIR = mm
SCHED_DIR = sched
USERSPACE_DIR = userspace
DRIVERS_DIR = drivers
INCLUDE_DIR = include
ISO_ROOT = iso_root
INITRD_DIR = initrd
TOOLS_DIR = tools

# Flags
CFLAGS = -std=gnu11 -ffreestanding -fno-pie -fno-pic -fno-stack-protector \
         -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mno-avx \
         -Wall -Wextra -Werror -O2 -g \
         -I$(INCLUDE_DIR) -I$(KERNEL_DIR) -I$(LIB_DIR) -I$(FS_DIR) -I$(MM_DIR) -I$(SCHED_DIR) -I$(DRIVERS_DIR)

LDFLAGS = -nostdlib -static -z max-page-size=0x1000 -T linker.ld

ASFLAGS = -f elf64

# Limine bootloader
LIMINE_GIT = https://github.com/limine-bootloader/limine.git
LIMINE_DIR = $(TOOLS_DIR)/limine
LIMINE_BIN = $(LIMINE_DIR)/limine-bios.sys $(LIMINE_DIR)/limine-bios-cd.bin $(LIMINE_DIR)/limine-uefi-cd.bin

# Source files
KERNEL_C_SRCS = $(wildcard $(KERNEL_DIR)/*.c)
KERNEL_ASM_SRCS = $(wildcard $(KERNEL_DIR)/*.asm)
LIB_C_SRCS = $(wildcard $(LIB_DIR)/*.c)
FS_C_SRCS = $(wildcard $(FS_DIR)/*.c)
MM_C_SRCS = $(wildcard $(MM_DIR)/*.c)
SCHED_C_SRCS = $(wildcard $(SCHED_DIR)/*.c)
DRIVERS_C_SRCS = $(wildcard $(DRIVERS_DIR)/*.c)

ALL_C_SRCS = $(KERNEL_C_SRCS) $(LIB_C_SRCS) $(FS_C_SRCS) $(MM_C_SRCS) $(SCHED_C_SRCS) $(DRIVERS_C_SRCS)
ALL_ASM_SRCS = $(KERNEL_ASM_SRCS)

ALL_OBJS = $(ALL_C_SRCS:%.c=$(BUILD_DIR)/%.o) $(ALL_ASM_SRCS:%.asm=$(BUILD_DIR)/%.o)

# Targets
KERNEL_ELF = $(BUILD_DIR)/kernel.elf
KERNEL_BIN = $(BUILD_DIR)/kernel.bin
ISO_IMAGE = $(BUILD_DIR)/myos.iso

.PHONY: all clean iso run debug limine tools

all: $(KERNEL_BIN) iso

# Build Limine bootloader
limine: $(LIMINE_BIN)

$(LIMINE_BIN):
	@mkdir -p $(TOOLS_DIR)
	git clone --depth 1 $(LIMINE_GIT) $(LIMINE_DIR)
	cd $(LIMINE_DIR) && make

# Compile C sources
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile ASM sources
$(BUILD_DIR)/%.o: %.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# Link kernel
$(KERNEL_ELF): $(ALL_OBJS) linker.ld
	$(LD) $(LDFLAGS) $(ALL_OBJS) -o $@
	$(SIZE) $@

# Create binary kernel (strip symbols for smaller size)
$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $< $@

# Create initrd
$(ISO_ROOT)/initrd.tar: $(INITRD_DIR)/*
	@mkdir -p $(ISO_ROOT)
	cd $(INITRD_DIR) && tar -cf ../$(ISO_ROOT)/initrd.tar .

# Create ISO
iso: $(KERNEL_BIN) $(LIMINE_BIN) $(ISO_ROOT)/initrd.tar
	@mkdir -p $(ISO_ROOT)/boot/limine
	cp $(KERNEL_BIN) $(ISO_ROOT)/boot/kernel.bin
	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/
	cp limine.cfg $(ISO_ROOT)/boot/limine/
	
	# Create BIOS-bootable ISO
	xorriso -as mkisofs \
		-b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISO_ROOT) -o $(ISO_IMAGE)
	
	# Make it hybrid bootable
	$(LIMINE_DIR)/limine bios-install $(ISO_IMAGE)

# Run in QEMU
run: iso
	qemu-system-x86_64 -cdrom $(ISO_IMAGE) -M q35 -m 512M -serial stdio -display gtk

# Run with KVM acceleration
run-kvm: iso
	qemu-system-x86_64 -cdrom $(ISO_IMAGE) -M q35 -m 512M -serial stdio -display gtk -enable-kvm -cpu host

# Debug with GDB
debug: iso
	qemu-system-x86_64 -cdrom $(ISO_IMAGE) -M q35 -m 512M -serial stdio -display gtk -s -S &
	gdb $(KERNEL_ELF) -ex "target remote localhost:1234" -ex "break kmain" -ex "continue"

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR) $(ISO_ROOT)

# Install cross-compiler (run once)
toolchain:
	@echo "Install cross-compiler first:"
	@echo "  Ubuntu/Debian: sudo apt install gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu"
	@echo "  Arch: pacman -S x86_64-elf-gcc x86_64-elf-binutils"
	@echo "  Or build from source: https://wiki.osdev.org/GCC_Cross-Compiler"

# Show help
help:
	@echo "Targets:"
	@echo "  all        - Build kernel and ISO"
	@echo "  iso        - Create bootable ISO"
	@echo "  run        - Run in QEMU (TCG)"
	@echo "  run-kvm    - Run in QEMU with KVM"
	@echo "  debug      - Debug with GDB"
	@echo "  clean      - Clean build artifacts"
	@echo "  limine     - Build Limine bootloader"
	@echo "  toolchain  - Show toolchain install instructions"