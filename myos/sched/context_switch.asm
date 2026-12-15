; Context Switch Assembly
; void context_switch(thread_t* old, thread_t* new)

bits 64

global context_switch

section .text

context_switch:
    ; RDI = old thread, RSI = new thread
    
    ; Save old thread context
    mov [rdi + 0x10], rsp      ; thread->rsp (offset 0x10 in thread_t)
    mov [rdi + 0x18], rbp      ; thread->rbp (saved in registers array)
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
    pushfq                     ; RFLAGS
    
    ; Save registers to old thread
    mov rax, [rsp + 8*15]      ; R15
    mov [rdi + 0x48], rax
    mov rax, [rsp + 8*14]      ; R14
    mov [rdi + 0x50], rax
    mov rax, [rsp + 8*13]      ; R13
    mov [rdi + 0x58], rax
    mov rax, [rsp + 8*12]      ; R12
    mov [rdi + 0x60], rax
    mov rax, [rsp + 8*11]      ; R11
    mov [rdi + 0x68], rax
    mov rax, [rsp + 8*10]      ; R10
    mov [rdi + 0x70], rax
    mov rax, [rsp + 8*9]       ; R9
    mov [rdi + 0x78], rax
    mov rax, [rsp + 8*8]       ; R8
    mov [rdi + 0x80], rax
    mov rax, [rsp + 8*7]       ; RBP
    mov [rdi + 0x38], rax
    mov rax, [rsp + 8*6]       ; RDI
    mov [rdi + 0x30], rax
    mov rax, [rsp + 8*5]       ; RSI
    mov [rdi + 0x28], rax
    mov rax, [rsp + 8*4]       ; RDX
    mov [rdi + 0x20], rax
    mov rax, [rsp + 8*3]       ; RCX
    mov [rdi + 0x40], rax
    mov rax, [rsp + 8*2]       ; RBX
    mov [rdi + 0x88], rax
    mov rax, [rsp + 8*1]       ; RAX
    mov [rdi + 0x90], rax
    mov rax, [rsp + 8*0]       ; RFLAGS
    mov [rdi + 0x98], rax
    
    add rsp, 8*16              ; Pop saved registers and RFLAGS
    
    ; Load new thread context
    mov rsp, [rsi + 0x10]      ; thread->rsp
    
    ; Restore registers
    mov rax, [rsi + 0x48]      ; R15
    push rax
    mov rax, [rsi + 0x50]      ; R14
    push rax
    mov rax, [rsi + 0x58]      ; R13
    push rax
    mov rax, [rsi + 0x60]      ; R12
    push rax
    mov rax, [rsi + 0x68]      ; R11
    push rax
    mov rax, [rsi + 0x70]      ; R10
    push rax
    mov rax, [rsi + 0x78]      ; R9
    push rax
    mov rax, [rsi + 0x80]      ; R8
    push rax
    mov rax, [rsi + 0x38]      ; RBP
    push rax
    mov rax, [rsi + 0x30]      ; RDI
    push rax
    mov rax, [rsi + 0x28]      ; RSI
    push rax
    mov rax, [rsi + 0x20]      ; RDX
    push rax
    mov rax, [rsi + 0x40]      ; RCX
    push rax
    mov rax, [rsi + 0x88]      ; RBX
    push rax
    mov rax, [rsi + 0x90]      ; RAX
    push rax
    
    mov rax, [rsi + 0x98]      ; RFLAGS
    push rax
    popfq
    
    ; Restore RIP by returning
    mov rax, [rsi + 0x08]      ; thread->rip
    push rax
    ret