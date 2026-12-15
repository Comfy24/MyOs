; ISR/IRQ Assembly Stubs
; These are called by the CPU and save state before calling C handlers

bits 64

extern isr_handler
extern irq_handler
extern syscall_handler_c

; Macro for ISR without error code
%macro ISR_NOERR 1
global isr%1
isr%1:
    push qword 0              ; Dummy error code
    push qword %1             ; Vector number
    jmp isr_common
%endmacro

; Macro for ISR with error code
%macro ISR_ERR 1
global isr%1
isr%1:
    push qword %1             ; Vector number
    jmp isr_common
%endmacro

; Macro for IRQ
%macro IRQ 1
global irq%1
irq%1:
    push qword 0              ; Dummy error code
    push qword %1 + 32        ; Vector number (IRQ + 32)
    jmp irq_common
%endmacro

section .text

; ISR 0-31 (exceptions)
ISR_NOERR 0   ; Division by zero
ISR_NOERR 1   ; Debug
ISR_NOERR 2   ; NMI
ISR_NOERR 3   ; Breakpoint
ISR_NOERR 4   ; Overflow
ISR_NOERR 5   ; Bound range exceeded
ISR_NOERR 6   ; Invalid opcode
ISR_NOERR 7   ; Device not available
ISR_ERR     8   ; Double fault (has error code)
ISR_NOERR 9   ; Coprocessor segment overrun
ISR_ERR     10  ; Invalid TSS
ISR_ERR     11  ; Segment not present
ISR_ERR     12  ; Stack segment fault
ISR_ERR     13  ; General protection fault
ISR_ERR     14  ; Page fault
ISR_NOERR 15  ; Reserved
ISR_NOERR 16  ; x87 FPU error
ISR_ERR     17  ; Alignment check
ISR_NOERR 18  ; Machine check
ISR_NOERR 19  ; SIMD FPU error
ISR_NOERR 20  ; Virtualization exception
ISR_NOERR 21  ; Control protection exception
ISR_NOERR 22  ; Reserved
ISR_NOERR 23  ; Reserved
ISR_NOERR 24  ; Reserved
ISR_NOERR 25  ; Reserved
ISR_NOERR 26  ; Reserved
ISR_NOERR 27  ; Reserved
ISR_NOERR 28  ; Reserved
ISR_NOERR 29  ; Reserved
ISR_NOERR 30  ; Reserved
ISR_NOERR 31  ; Reserved

; Common ISR handler
isr_common:
    ; Save registers
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    
    ; Save segment registers
    mov rax, ds
    push rax
    mov rax, es
    push rax
    mov rax, fs
    push rax
    mov rax, gs
    push rax
    
    ; Set kernel data segments
    mov ax, 0x10  ; Kernel data selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; RDI = pointer to interrupt frame (on stack)
    mov rdi, rsp
    
    ; Call C handler
    call isr_handler
    
    ; Restore segment registers
    pop rax
    mov gs, ax
    pop rax
    mov fs, ax
    pop rax
    mov es, ax
    pop rax
    mov ds, ax
    
    ; Restore general registers
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    ; Remove vector and error code
    add rsp, 16
    
    ; Return from interrupt
    iretq

; IRQ 0-15
IRQ 0   ; Timer
IRQ 1   ; Keyboard
IRQ 2   ; Cascade
IRQ 3   ; COM2
IRQ 4   ; COM1
IRQ 5   ; LPT2
IRQ 6   ; Floppy
IRQ 7   ; LPT1
IRQ 8   ; RTC
IRQ 9   ; ACPI
IRQ 10  ; Available
IRQ 11  ; Available
IRQ 12  ; PS/2 Mouse
IRQ 13  ; FPU
IRQ 14  ; Primary ATA
IRQ 15  ; Secondary ATA

; Common IRQ handler
irq_common:
    ; Save registers (same as isr_common)
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    
    mov rax, ds
    push rax
    mov rax, es
    push rax
    mov rax, fs
    push rax
    mov rax, gs
    push rax
    
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    mov rdi, rsp
    call irq_handler
    
    pop rax
    mov gs, ax
    pop rax
    mov fs, ax
    pop rax
    mov es, ax
    pop rax
    mov ds, ax
    
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    add rsp, 16
    iretq

; Syscall handler (interrupt 0x80)
global syscall_handler
syscall_handler:
    ; Save user registers
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    
    mov rax, ds
    push rax
    mov rax, es
    push rax
    mov rax, fs
    push rax
    mov rax, gs
    push rax
    
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    mov rdi, rsp
    call syscall_handler_c
    
    pop rax
    mov gs, ax
    pop rax
    mov fs, ax
    pop rax
    mov es, ax
    pop rax
    mov ds, ax
    
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    add rsp, 16
    iretq