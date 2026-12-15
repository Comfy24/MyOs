; MyOS Kernel Entry Point - x86_64
; Called by Limine bootloader

bits 64
section .text._start

global _start
extern kmain
extern gdt_init
extern idt_init
extern pic_remap
extern pmm_init
extern vmm_init
extern heap_init
extern sched_init
extern fs_init
extern syscall_init
extern userspace_init
extern serial_init
extern vga_init
extern keyboard_init
extern acpi_init
extern apic_init
extern lapic_timer_init
extern hpet_init

; Limine bootloader requests
section .limine_requests
align 8

; Request: Base revision (required)
limine_base_rev_request:
    dq 0xF618E4A5, 0xB9E9F1D8  ; UUID for base revision
    dq 0                      ; revision (0 = latest)
    dq 0                      ; response pointer

; Request: Kernel entry point (required)
limine_kernel_entry_request:
    dq 0xC7E1D2B0, 0x147A7F1E
    dq _start
    dq 0

; Request: Kernel file (optional but useful)
limine_kernel_file_request:
    dq 0xAD97E90E, 0x8331D4D0
    dq 0  ; response pointer

; Request: Memory map
limine_memmap_request:
    dq 0x67CF3F9D, 0x3A3E8E0B
    dq 0  ; response pointer

; Request: Framebuffer
limine_framebuffer_request:
    dq 0x9D5827D1, 0x88455D8A
    dq 0  ; response pointer

; Request: Terminal
limine_terminal_request:
    dq 0xC8AC5931, 0x16924F0D
    dq 0  ; response pointer

; Request: HHDM (Higher Half Direct Map)
limine_hhdm_request:
    dq 0x48D61BC8, 0x8A9D1F2E
    dq 0  ; response pointer

; Request: Kernel address
limine_kernel_address_request:
    dq 0x71BA7686, 0x8B0D5F3C
    dq 0  ; response pointer

; Request: RSDP (ACPI)
limine_rsdp_request:
    dq 0x9E1A0D23, 0x4C3B8F7E
    dq 0  ; response pointer

; Request: SMP
limine_smp_request:
    dq 0x95A67B81, 0x5E8D4C2F
    dq 0  ; response pointer

; Request: Module (initrd)
limine_module_request:
    dq 0x3E7E2D1C, 0x8B6A4F9D
    dq 0  ; response pointer

; Request: Paging mode
limine_paging_mode_request:
    dq 0xA9E6B4D2, 0x3F8C1E7A
    dq 1  ; mode: 1 = 4-level paging (x86_64 default)
    dq 0  ; response pointer

; Request: Stack size
limine_stack_size_request:
    dq 0x224DFC13, 0xB5E8A9C7
    dq 0x10000  ; 64 KiB stack
    dq 0  ; response pointer

; Terminator
limine_requests_end:
    dq 0, 0

section .text._start

_start:
    ; We are in long mode, GDT/IDT not yet set up
    ; RSP is set by Limine (64 KiB stack)
    
    ; Clear interrupt flag
    cli
    
    ; Save bootloader info pointers (passed in registers by Limine)
    ; RDI = base revision response
    ; RSI = memory map response
    ; RDX = kernel address response
    ; RCX = RSDP response
    ; R8  = module response
    ; R9  = framebuffer response
    
    mov [boot_info_base_rev], rdi
    mov [boot_info_memmap], rsi
    mov [boot_info_kernel_addr], rdx
    mov [boot_info_rsdp], rcx
    mov [boot_info_module], r8
    mov [boot_info_framebuffer], r9
    
    ; Initialize serial early for debug output
    call serial_init
    
    ; Print early boot message
    mov rdi, msg_early_boot
    call serial_puts
    
    ; Initialize GDT
    call gdt_init
    mov rdi, msg_gdt_done
    call serial_puts
    
    ; Initialize IDT
    call idt_init
    mov rdi, msg_idt_done
    call serial_puts
    
    ; Remap PIC
    call pic_remap
    mov rdi, msg_pic_done
    call serial_puts
    
    ; Initialize physical memory manager
    call pmm_init
    mov rdi, msg_pmm_done
    call serial_puts
    
    ; Initialize virtual memory manager (paging)
    call vmm_init
    mov rdi, msg_vmm_done
    call serial_puts
    
    ; Initialize kernel heap
    call heap_init
    mov rdi, msg_heap_done
    call serial_puts
    
    ; Initialize ACPI (for HPET, APIC, etc.)
    call acpi_init
    mov rdi, msg_acpi_done
    call serial_puts
    
    ; Initialize APIC
    call apic_init
    mov rdi, msg_apic_done
    call serial_puts
    
    ; Initialize LAPIC timer
    call lapic_timer_init
    mov rdi, msg_lapic_done
    call serial_puts
    
    ; Initialize HPET
    call hpet_init
    mov rdi, msg_hpet_done
    call serial_puts
    
    ; Initialize scheduler
    call sched_init
    mov rdi, msg_sched_done
    call serial_puts
    
    ; Initialize filesystem
    call fs_init
    mov rdi, msg_fs_done
    call serial_puts
    
    ; Initialize syscalls
    call syscall_init
    mov rdi, msg_syscall_done
    call serial_puts
    
    ; Initialize userspace support
    call userspace_init
    mov rdi, msg_userspace_done
    call serial_puts
    
    ; Initialize keyboard
    call keyboard_init
    mov rdi, msg_kbd_done
    call serial_puts
    
    ; Initialize VGA console
    call vga_init
    mov rdi, msg_vga_done
    call serial_puts
    
    ; Enable interrupts
    sti
    
    ; Call main kernel function
    call kmain
    
    ; Should never reach here
    cli
.halt:
    hlt
    jmp .halt

; Boot info storage
section .bss
align 8
boot_info_base_rev:       resq 1
boot_info_memmap:         resq 1
boot_info_kernel_addr:    resq 1
boot_info_rsdp:           resq 1
boot_info_module:         resq 1
boot_info_framebuffer:    resq 1

section .rodata
msg_early_boot:     db "[BOOT] MyOS starting...", 10, 0
msg_gdt_done:       db "[BOOT] GDT initialized", 10, 0
msg_idt_done:       db "[BOOT] IDT initialized", 10, 0
msg_pic_done:       db "[BOOT] PIC remapped", 10, 0
msg_pmm_done:       db "[BOOT] PMM initialized", 10, 0
msg_vmm_done:       db "[BOOT] VMM initialized", 10, 0
msg_heap_done:      db "[BOOT] Heap initialized", 10, 0
msg_acpi_done:      db "[BOOT] ACPI initialized", 10, 0
msg_apic_done:      db "[BOOT] APIC initialized", 10, 0
msg_lapic_done:     db "[BOOT] LAPIC timer initialized", 10, 0
msg_hpet_done:      db "[BOOT] HPET initialized", 10, 0
msg_sched_done:     db "[BOOT] Scheduler initialized", 10, 0
msg_fs_done:        db "[BOOT] Filesystem initialized", 10, 0
msg_syscall_done:   db "[BOOT] Syscalls initialized", 10, 0
msg_userspace_done: db "[BOOT] Userspace initialized", 10, 0
msg_kbd_done:       db "[BOOT] Keyboard initialized", 10, 0
msg_vga_done:       db "[BOOT] VGA console initialized", 10, 0