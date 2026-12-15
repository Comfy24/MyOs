# MyOS - A Modern x86_64 Operating System

A from-scratch operating system with process scheduling, virtual memory, filesystem support, and userspace execution.

## Features

- **Bootloader**: Limine (UEFI + BIOS)
- **Architecture**: x86_64 (long mode)
- **Memory Management**: 4-level paging, PMM (bitmap), VMM, kernel heap
- **Scheduler**: Preemptive round-robin, kernel/user threads, processes
- **Filesystem**: VFS with ramfs implementation
- **Syscalls**: Basic POSIX-like interface (read, write, open, close, exit, sleep, etc.)
- **Userspace**: ELF loading, user-mode execution
- **Drivers**: Serial, PIT timer, VGA console, PS/2 keyboard (planned)

## Directory Structure

```
myos/
├── boot/              # Bootloader integration (Limine)
├── kernel/            # Kernel core (entry, gdt, idt, pic, syscall)
├── mm/                # Memory management (pmm, vmm, heap)
├── sched/             # Scheduler (threads, processes, context switch)
├── fs/                # Filesystem (vfs, ramfs)
├── drivers/           # Hardware drivers (serial, timer, vga)
├── userspace/         # Userspace support (ELF loader)
├── initrd/            # Initial ramdisk programs
├── include/           # Kernel headers
├── tools/             # Build tools
├── build/             # Build output
├── iso_root/          # ISO filesystem root
├── Makefile           # Main build system
├── linker.ld          # Kernel linker script
└── limine.cfg         # Limine config
```

## Building

### Prerequisites

1. **Cross-compiler** (x86_64-elf-gcc):
   ```bash
   # Ubuntu/Debian
   sudo apt install gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu
   
   # Arch
   pacman -S x86_64-elf-gcc x86_64-elf-binutils
   
   # Or build from source:
   cd tools && ./build_toolchain.sh
   export PATH=$HOME/opt/cross/bin:$PATH
   ```

2. **Build tools**:
   ```bash
   sudo apt install nasm xorriso mtools python3 tar
   ```

### Build Kernel and ISO

```bash
# Build Limine bootloader
make limine

# Build kernel and ISO
make iso

# Run in QEMU
make run

# Run with KVM acceleration
make run-kvm

# Debug with GDB
make debug
```

### Build Userspace Programs

```bash
# Build initrd with userspace programs
python3 tools/build_initrd.py
```

## Testing

The OS will boot to a kernel console showing:
- Memory map
- Module (initrd) info
- Framebuffer info
- Scheduler initialization

Press keys to see keyboard input (when PS/2 driver is implemented).

## Development

### Adding a New Syscall

1. Add syscall number in `kernel/syscall.c`
2. Implement handler function
3. Add to syscall table in `syscall_init()`
4. Userspace wrapper in `initrd/init.c`

### Adding a Filesystem

1. Implement `vnode_ops` structure
2. Implement `mount()` function
3. Register with `vfs_register_fs()`

### Kernel Logging

Use `klog()`, `kdebug()`, `kinfo()`, `kwarn()`, `kerror()` from `kernel.h`.

Output goes to serial port (COM1) - view in QEMU with `-serial stdio`.

## Architecture Notes

### Memory Layout

```
0x0000000000000000 - 0x00007FFFFFFFFFFF  User space (128 TiB)
0xFFFF800000000000 - 0xFFFF80000FFFFFFF  Kernel direct map (1 TiB)
0xFFFF800010000000 - 0xFFFF80004FFFFFFF  Kernel heap (1 GiB)
0xFFFF800050000000 - ...                  Kernel modules, etc.
0xFFFFFFFFFFFFF000 - 0xFFFFFFFFFFFFFFFF  Kernel stack, GDT, IDT, TSS
```

### Thread/Process Model

- Each process has its own address space (PML4)
- Threads share process address space
- Kernel threads use kernel address space
- Context switch saves/restores all registers

### Interrupt Handling

- IDT with 256 entries
- IST for double fault
- PIC remapped to 0x20-0x2F
- Syscall via INT 0x80

## Roadmap

- [ ] PS/2 keyboard/mouse driver
- [ ] PCI enumeration
- [ ] AHCI/SATA driver
- [ ] FAT32/ext2 filesystem
- [ ] Network stack (virtio-net)
- [ ] Graphics framebuffer driver
- [ ] Shell with builtins
- [ ] Dynamic linking (ELF shared libraries)
- [ ] SMP support
- [ ] System V IPC

## License

MIT License - See LICENSE file for details.

## Resources

- [OSDev Wiki](https://wiki.osdev.org/)
- [Limine Bootloader](https://github.com/limine-bootloader/limine)
- [x86_64 Architecture](https://wiki.osdev.org/X86-64)
- [ELF Specification](https://refspecs.linuxfoundation.org/elf/)