/* Interrupt Descriptor Table (IDT) */

#include <kernel.h>

/* IDT entry structure */
struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

/* IDT pointer */
struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idt_ptr;

/* Exception handler type */
typedef void (*isr_handler_t)(struct interrupt_frame*);

/* Interrupt frame (pushed by CPU) */
struct interrupt_frame {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
} __attribute__((packed));

/* Extended interrupt frame (with error code) */
struct interrupt_frame_err {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
    uint64_t error_code;
} __attribute__((packed));

/* IRQ handler type */
typedef void (*irq_handler_t)(struct interrupt_frame*);

static isr_handler_t isr_handlers[32];
static irq_handler_t irq_handlers[16];

/* IDT type attributes */
#define IDT_TYPE_INTERRUPT_64  0x8E  /* Present, Ring 0, 64-bit interrupt gate */
#define IDT_TYPE_TRAP_64       0x8F  /* Present, Ring 0, 64-bit trap gate */
#define IDT_TYPE_USER_INT_64   0xEE  /* Present, Ring 3, 64-bit interrupt gate */
#define IDT_TYPE_SYSCALL       0xEE  /* Present, Ring 3, 64-bit interrupt gate (for syscall) */

void idt_set_entry(int index, uint64_t handler, uint16_t selector, uint8_t type_attr, uint8_t ist) {
    idt[index].offset_low   = handler & 0xFFFF;
    idt[index].offset_mid   = (handler >> 16) & 0xFFFF;
    idt[index].offset_high  = (handler >> 32) & 0xFFFFFFFF;
    idt[index].selector     = selector;
    idt[index].ist          = ist;
    idt[index].type_attr    = type_attr;
    idt[index].reserved     = 0;
}
void idt_init(void) {
    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base = (uint64_t)&idt;
    
    /* Clear all handlers */
    memset(isr_handlers, 0, sizeof(isr_handlers));
    memset(irq_handlers, 0, sizeof(irq_handlers));
    
    /* Set up exception handlers (0-31) */
    extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);
    extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);
    extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);
    extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
    extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);
    extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);
    extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);
    extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);
    
    idt_set_entry(0,  (uint64_t)isr0,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(1,  (uint64_t)isr1,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(2,  (uint64_t)isr2,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(3,  (uint64_t)isr3,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(4,  (uint64_t)isr4,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(5,  (uint64_t)isr5,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(6,  (uint64_t)isr6,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(7,  (uint64_t)isr7,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(8,  (uint64_t)isr8,  1*8, IDT_TYPE_INTERRUPT_64, 1);
    idt_set_entry(9,  (uint64_t)isr9,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(10, (uint64_t)isr10, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(11, (uint64_t)isr11, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(12, (uint64_t)isr12, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(13, (uint64_t)isr13, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(14, (uint64_t)isr14, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(15, (uint64_t)isr15, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(16, (uint64_t)isr16, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(17, (uint64_t)isr17, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(18, (uint64_t)isr18, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(19, (uint64_t)isr19, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(20, (uint64_t)isr20, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(21, (uint64_t)isr21, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(22, (uint64_t)isr22, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(23, (uint64_t)isr23, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(24, (uint64_t)isr24, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(25, (uint64_t)isr25, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(26, (uint64_t)isr26, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(27, (uint64_t)isr27, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(28, (uint64_t)isr28, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(29, (uint64_t)isr29, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(30, (uint64_t)isr30, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(31, (uint64_t)isr31, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    
    /* Set up IRQ handlers (32-47) */
    extern void irq0(void);  extern void irq1(void);  extern void irq2(void);  extern void irq3(void);
    extern void irq4(void);  extern void irq5(void);  extern void irq6(void);  extern void irq7(void);
    extern void irq8(void);  extern void irq9(void);  extern void irq10(void); extern void irq11(void);
    extern void irq12(void); extern void irq13(void); extern void irq14(void); extern void irq15(void);
    
    idt_set_entry(32, (uint64_t)irq0,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(33, (uint64_t)irq1,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(34, (uint64_t)irq2,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(35, (uint64_t)irq3,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(36, (uint64_t)irq4,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(37, (uint64_t)irq5,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(38, (uint64_t)irq6,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(39, (uint64_t)irq7,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(40, (uint64_t)irq8,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(41, (uint64_t)irq9,  1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(42, (uint64_t)irq10, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(43, (uint64_t)irq11, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(44, (uint64_t)irq12, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(45, (uint64_t)irq13, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(46, (uint64_t)irq14, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    idt_set_entry(47, (uint64_t)irq15, 1*8, IDT_TYPE_INTERRUPT_64, 0);
    
    /* Syscall entry (vector 0x80) */
    extern void syscall_handler(void);
    idt_set_entry(0x80, (uint64_t)syscall_handler, 1*8, IDT_TYPE_SYSCALL, 0);
    
    /* Load IDT */
    asm volatile("lidt %0" :: "m"(idt_ptr));
}

void isr_register_handler(int vector, isr_handler_t handler) {
    if (vector < 32) {
        isr_handlers[vector] = handler;
    }
}

void irq_register_handler(int irq, irq_handler_t handler) {
    if (irq < 16) {
        irq_handlers[irq] = handler;
    }
}
/* Default exception handler */
void isr_default_handler(struct interrupt_frame* frame) {
    static const char* exceptions[] = {
        "Division by zero",
        "Debug",
        "NMI",
        "Breakpoint",
        "Overflow",
        "Bound range exceeded",
        "Invalid opcode",
        "Device not available",
        "Double fault",
        "Coprocessor segment overrun",
        "Invalid TSS",
        "Segment not present",
        "Stack segment fault",
        "General protection fault",
        "Page fault",
        "Reserved",
        "x87 FPU error",
        "Alignment check",
        "Machine check",
        "SIMD FPU error",
        "Virtualization exception",
        "Control protection exception",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved"
    };
    
    kerror("Exception %d: %s", (int)frame->rip, exceptions[frame->rip < 32 ? frame->rip : 0]);
    kerror("  RIP: 0x%016lx  CS: 0x%04lx  RFLAGS: 0x%016lx", frame->rip, frame->cs, frame->rflags);
    kerror("  RSP: 0x%016lx  SS: 0x%04lx", frame->rsp, frame->ss);
    
    panic("Unhandled exception");
}

/* Default IRQ handler */
void irq_default_handler(struct interrupt_frame* frame) {
    int irq = (int)frame->rip - 32;
    kwarn("Unhandled IRQ %d", irq);
    
    /* Send EOI to PIC */
    if (irq >= 8) outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

/* Assembly stubs for ISRs (defined in isr.asm) */
extern void isr_stub_table(void);

/* ISR handler called from assembly */
void isr_handler(struct interrupt_frame* frame) {
    uint64_t vector = frame->rip;
    
    if (vector < 32 && isr_handlers[vector]) {
        isr_handlers[vector](frame);
    } else {
        isr_default_handler(frame);
    }
}

/* IRQ handler called from assembly */
void irq_handler(struct interrupt_frame* frame) {
    uint64_t irq = frame->rip - 32;
    
    if (irq < 16 && irq_handlers[irq]) {
        irq_handlers[irq](frame);
    } else {
        irq_default_handler(frame);
    }
    
    /* Send EOI */
    if (irq >= 8) outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

/* Syscall handler called from assembly */
void syscall_handler_c(struct interrupt_frame* frame) {
    /* Syscall number in RAX, args in RDI, RSI, RDX, R10, R8, R9 */
    extern int64_t syscall_dispatch(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
    int64_t ret = syscall_dispatch(frame->rip, frame->cs, frame->rflags, frame->rsp, frame->ss, 0);
    frame->rip = ret;
}