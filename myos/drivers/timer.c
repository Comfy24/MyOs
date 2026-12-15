/* PIT (Programmable Interval Timer) Driver */

#include <kernel.h>

#define PIT_CH0      0x40
#define PIT_CMD      0x43
#define PIT_FREQ     1193182

static uint64_t pit_ticks = 0;

void pit_init(uint32_t frequency) {
    uint32_t divisor = PIT_FREQ / frequency;
    
    /* Channel 0, lobyte/hibyte, rate generator */
    outb(PIT_CMD, 0x36);
    outb(PIT_CH0, divisor & 0xFF);
    outb(PIT_CH0, (divisor >> 8) & 0xFF);
    
    /* Register IRQ0 handler */
    irq_register_handler(0, pit_handler);
    
    kinfo("PIT initialized at %u Hz", frequency);
}

void pit_handler(struct interrupt_frame* frame) {
    pit_ticks++;
    sched_timer_tick();
    
    /* Send EOI */
    outb(0x20, 0x20);
}

uint64_t pit_get_ticks(void) {
    return pit_ticks;
}

/* HPET (High Precision Event Timer) - Stub */
void hpet_init(void) {
    kinfo("HPET: Not implemented, using PIT");
}

/* ACPI - Stub */
void acpi_init(void) {
    kinfo("ACPI: Not implemented");
    void* rsdp = get_rsdp();
    if (rsdp) {
        kinfo("RSDP found at 0x%p", rsdp);
    }
}

/* APIC - Stub */
void apic_init(void) {
    kinfo("APIC: Not implemented");
}

void lapic_timer_init(void) {
    kinfo("LAPIC timer: Not implemented");
}