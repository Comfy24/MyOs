/* Global Descriptor Table (GDT) */

#include <kernel.h>

/* GDT entry structure */
struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

/* GDT pointer */
struct gdt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

/* TSS structure */
struct tss {
    uint32_t reserved0;
    uint64_t rsp[3];
    uint64_t reserved1;
    uint64_t ist[7];
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iopb_offset;
} __attribute__((packed));

static struct gdt_entry gdt[7];
static struct gdt_ptr gdt_ptr;
static struct tss tss;

/* GDT access byte flags */
#define GDT_ACCESS_PRESENT    0x80
#define GDT_ACCESS_RING0      0x00
#define GDT_ACCESS_RING3      0x60
#define GDT_ACCESS_SYSTEM     0x10
#define GDT_ACCESS_CODE       0x08
#define GDT_ACCESS_DATA       0x00
#define GDT_ACCESS_EXECUTABLE 0x08
#define GDT_ACCESS_RW         0x02
#define GDT_ACCESS_DC         0x04

/* GDT granularity flags */
#define GDT_GRAN_4K      0x80
#define GDT_GRAN_32BIT   0x40
#define GDT_GRAN_64BIT   0x20
#define GDT_GRAN_AVL     0x10

void gdt_set_entry(int index, uint64_t base, uint64_t limit, uint8_t access, uint8_t gran) {
    gdt[index].base_low    = base & 0xFFFF;
    gdt[index].base_mid    = (base >> 16) & 0xFF;
    gdt[index].base_high   = (base >> 24) & 0xFF;
    gdt[index].limit_low   = limit & 0xFFFF;
    gdt[index].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[index].access      = access;
}

void gdt_init(void) {
    gdt_ptr.limit = sizeof(gdt) - 1;
    gdt_ptr.base = (uint64_t)&gdt;
    
    /* Null descriptor */
    gdt_set_entry(0, 0, 0, 0, 0);
    
    /* Kernel code segment (64-bit) */
    gdt_set_entry(1, 0, 0xFFFFF,
        GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | GDT_ACCESS_SYSTEM | GDT_ACCESS_CODE | GDT_ACCESS_RW,
        GDT_GRAN_4K | GDT_GRAN_64BIT);
    
    /* Kernel data segment */
    gdt_set_entry(2, 0, 0xFFFFF,
        GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | GDT_ACCESS_SYSTEM | GDT_ACCESS_DATA | GDT_ACCESS_RW,
        GDT_GRAN_4K | GDT_GRAN_32BIT);
    
    /* User data segment (ring 3) */
    gdt_set_entry(3, 0, 0xFFFFF,
        GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | GDT_ACCESS_SYSTEM | GDT_ACCESS_DATA | GDT_ACCESS_RW,
        GDT_GRAN_4K | GDT_GRAN_32BIT);
    
    /* User code segment (64-bit, ring 3) */
    gdt_set_entry(4, 0, 0xFFFFF,
        GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | GDT_ACCESS_SYSTEM | GDT_ACCESS_CODE | GDT_ACCESS_RW,
        GDT_GRAN_4K | GDT_GRAN_64BIT);
    
    /* TSS descriptor (2 entries for 64-bit) */
    uint64_t tss_base = (uint64_t)&tss;
    uint64_t tss_limit = sizeof(tss) - 1;
    
    gdt[5].base_low    = tss_base & 0xFFFF;
    gdt[5].base_mid    = (tss_base >> 16) & 0xFF;
    gdt[5].base_high   = (tss_base >> 24) & 0xFF;
    gdt[5].limit_low   = tss_limit & 0xFFFF;
    gdt[5].granularity = ((tss_limit >> 16) & 0x0F) | (GDT_GRAN_32BIT & 0xF0);
    gdt[5].access      = GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | GDT_ACCESS_SYSTEM | 0x9; /* 64-bit TSS available */
    
    gdt[6].base_low    = (tss_base >> 32) & 0xFFFFFFFF;
    gdt[6].base_mid    = 0;
    gdt[6].base_high   = 0;
    gdt[6].limit_low   = 0;
    gdt[6].granularity = 0;
    gdt[6].access      = 0;
    
    /* Initialize TSS */
    memset(&tss, 0, sizeof(tss));
    tss.iopb_offset = sizeof(tss);
    
    /* Load GDT */
    asm volatile("lgdt %0" :: "m"(gdt_ptr));
    
    /* Load TSS */
    asm volatile("ltr %%ax" :: "a"(5 * 8));
    
    /* Reload segment registers */
    asm volatile(
        "mov %0, %%ds\n"
        "mov %0, %%es\n"
        "mov %0, %%fs\n"
        "mov %0, %%gs\n"
        "mov %0, %%ss\n"
        :: "r"(2 * 8)
    );
    
    /* Far jump to reload CS */
    asm volatile("push %0; push $1f; retf; 1:" :: "i"(1 * 8));
}

void gdt_set_kernel_stack(uint64_t stack_top) {
    tss.rsp[0] = stack_top;
}

void gdt_set_user_stack(uint64_t stack_top) {
    tss.rsp[1] = stack_top;
}