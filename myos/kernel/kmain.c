/* MyOS Kernel Main */

#include <kernel.h>

/* External init functions */
extern void serial_init(void);
extern void serial_puts(const char*);
extern void serial_putc(char);
extern void gdt_init(void);
extern void idt_init(void);
extern void pic_remap(void);
extern void pmm_init(void);
extern void vmm_init(void);
extern void heap_init(void);
extern void sched_init(void);
extern void fs_init(void);
extern void syscall_init(void);
extern void userspace_init(void);
extern void vga_init(void);
extern void acpi_init(void);
extern void apic_init(void);
extern void lapic_timer_init(void);
extern void hpet_init(void);

/* External global variables */
extern thread_t* current_thread;
extern process_t* current_process;

/* Kernel command line */
char* kernel_cmdline = "";

/* Boot info (populated by entry.asm) */
struct limine_base_rev_response* boot_info_base_rev = NULL;
struct limine_memmap_response* boot_info_memmap = NULL;
struct limine_kernel_address_response* boot_info_kernel_addr = NULL;
struct limine_rsdp_response* boot_info_rsdp = NULL;
struct limine_module_response* boot_info_module = NULL;
struct limine_framebuffer_response* boot_info_framebuffer = NULL;
/* Panic function */
void panic(const char* fmt, ...) {
    cpu_disable_interrupts();
    
    serial_puts("\n\n*** KERNEL PANIC ***\n");
    
    va_list args;
    va_start(args, fmt);
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    
    serial_puts(buf);
    serial_puts("\n");
    
    serial_puts("System halted.\n");
    
    for (;;) {
        cpu_halt();
    }
}

void assert(bool condition, const char* msg) {
    if (!condition) {
        panic("Assertion failed: %s", msg);
    }
}

/* Simple vsnprintf for panic */
int vsnprintf(char* buf, size_t size, const char* fmt, va_list args) {
    size_t i = 0;
    while (*fmt && i < size - 1) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 's': {
                    char* s = va_arg(args, char*);
                    while (*s && i < size - 1) buf[i++] = *s++;
                    break;
                }
                case 'd': {
                    int d = va_arg(args, int);
                    char tmp[32];
                    int n = 0;
                    if (d == 0) tmp[n++] = '0';
                    else if (d < 0) { buf[i++] = '-'; d = -d; }
                    while (d > 0) { tmp[n++] = '0' + d % 10; d /= 10; }
                    while (n--) buf[i++] = tmp[n];
                    break;
                }
                case 'x': {
                    uint64_t x = va_arg(args, uint64_t);
                    char tmp[32];
                    int n = 0;
                    if (x == 0) tmp[n++] = '0';
                    while (x > 0) {
                        int d = x & 0xF;
                        tmp[n++] = d < 10 ? '0' + d : 'a' + d - 10;
                        x >>= 4;
                    }
                    while (n--) buf[i++] = tmp[n];
                    break;
                }
                case 'p': {
                    uint64_t p = va_arg(args, uint64_t);
                    buf[i++] = '0';
                    buf[i++] = 'x';
                    char tmp[32];
                    int n = 0;
                    if (p == 0) tmp[n++] = '0';
                    while (p > 0) {
                        int d = p & 0xF;
                        tmp[n++] = d < 10 ? '0' + d : 'a' + d - 10;
                        p >>= 4;
                    }
                    while (n--) buf[i++] = tmp[n];
                    break;
                }
                case 'c': {
                    buf[i++] = va_arg(args, int);
                    break;
                }
                case '%': {
                    buf[i++] = '%';
                    break;
                }
                default:
                    buf[i++] = '%';
                    buf[i++] = *fmt;
            }
        } else {
            buf[i++] = *fmt;
        }
        fmt++;
    }
    buf[i] = '\0';
    return i;
}

/* klog implementation */
static int log_level = LOG_DEBUG;

void klog(int level, const char* fmt, ...) {
    if (level < log_level) return;
    
    static const char* prefixes[] = {"[DEBUG] ", "[INFO]  ", "[WARN]  ", "[ERROR] "};
    
    va_list args;
    va_start(args, fmt);
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    
    serial_puts(prefixes[level]);
    serial_puts(buf);
    serial_puts("\n");
}
/* Get memory map from Limine */
struct limine_memmap_response* get_memmap(void) {
    return boot_info_memmap;
}

/* Get RSDP for ACPI */
void* get_rsdp(void) {
    if (boot_info_rsdp) return boot_info_rsdp->address;
    return NULL;
}

/* Get module (initrd) */
struct limine_module_response* get_module(void) {
    return boot_info_module;
}

/* Get framebuffer info */
struct limine_framebuffer_response* get_framebuffer(void) {
    return boot_info_framebuffer;
}

/* Kernel main entry point */
void kmain(void) {
    kinfo("=== MyOS %s ===", KERNEL_VERSION);
    kinfo("Kernel loaded at: 0x%p", boot_info_kernel_addr ? boot_info_kernel_addr->physical_base : 0);
    kinfo("Kernel virtual base: 0x%p", boot_info_kernel_addr ? boot_info_kernel_addr->virtual_base : 0);
    
    /* Print memory map */
    if (boot_info_memmap) {
        kinfo("Memory map (%d entries):", boot_info_memmap->entry_count);
        for (size_t i = 0; i < boot_info_memmap->entry_count; i++) {
            struct limine_memmap_entry* e = boot_info_memmap->entries[i];
            static const char* types[] = {"Usable", "Reserved", "ACPI Reclaim", "ACPI NVS", "Bad Memory", "Framebuffer", "Bootloader", "Kernel/Modules"};
            const char* type_str = e->type < 8 ? types[e->type] : "Unknown";
            kinfo("  [%zu] 0x%016lx - 0x%016lx (%lu KiB) %s",
                  i, e->base, e->base + e->length - 1, e->length / 1024, type_str);
        }
    }
    
    /* Print module info (initrd) */
    if (boot_info_module && boot_info_module->module_count > 0) {
        for (size_t i = 0; i < boot_info_module->module_count; i++) {
            struct limine_file* mod = boot_info_module->modules[i];
            kinfo("Module %zu: %s at 0x%p (size: %lu bytes)",
                  i, mod->path, mod->address, mod->size);
        }
    }
    
    /* Print framebuffer info */
    if (boot_info_framebuffer && boot_info_framebuffer->framebuffer_count > 0) {
        struct limine_framebuffer* fb = boot_info_framebuffer->framebuffers[0];
        kinfo("Framebuffer: %dx%d @ 0x%p, bpp=%d, pitch=%d",
              fb->width, fb->height, fb->address, fb->bpp, fb->pitch);
    }
    
    /* Initialize scheduler (starts first thread) */
    kinfo("Starting scheduler...");
    sched_init();
    
    /* Create init process */
    kinfo("Creating init process...");
    /* TODO: Load and execute init from initrd */
    
    /* Main kernel loop - scheduler should never return */
    kerror("Scheduler returned! This should not happen.");
    panic("Scheduler returned unexpectedly");
}

/* Idle thread function */
void idle_thread(void) {
    for (;;) {
        cpu_halt();
    }
}