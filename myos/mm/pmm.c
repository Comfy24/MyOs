/* Physical Memory Manager (PMM) */

#include <kernel.h>

/* Memory region types (Limine) */
#define LIMINE_MEMMAP_USABLE        0
#define LIMINE_MEMMAP_RESERVED      1
#define LIMINE_MEMMAP_ACPI_RECLAIM  2
#define LIMINE_MEMMAP_ACPI_NVS      3
#define LIMINE_MEMMAP_BAD_MEMORY    4
#define LIMINE_MEMMAP_FRAMEBUFFER   5
#define LIMINE_MEMMAP_BOOTLOADER    6
#define LIMINE_MEMMAP_KERNEL_MODULE 7

/* PMM bitmap - each bit represents a 4 KiB page */
static uint64_t* pmm_bitmap = NULL;
static uint64_t pmm_total_pages = 0;
static uint64_t pmm_free_pages = 0;
static uint64_t pmm_bitmap_size = 0;
static uint64_t pmm_max_addr = 0;

/* Memory regions from bootloader */
struct pmm_region {
    uint64_t base;
    uint64_t length;
    uint64_t type;
};
static struct pmm_region pmm_regions[PMM_MAX_REGIONS];
static int pmm_region_count = 0;
void pmm_init(void) {
    struct limine_memmap_response* memmap = get_memmap();
    if (!memmap) {
        panic("No memory map from bootloader");
    }
    
    kinfo("Initializing PMM...");
    
    /* Find max address and count usable pages */
    for (size_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry* entry = memmap->entries[i];
        
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            uint64_t end = entry->base + entry->length;
            if (end > pmm_max_addr) pmm_max_addr = end;
        }
        
        /* Store region */
        if (pmm_region_count < PMM_MAX_REGIONS) {
            pmm_regions[pmm_region_count].base = entry->base;
            pmm_regions[pmm_region_count].length = entry->length;
            pmm_regions[pmm_region_count].type = entry->type;
            pmm_region_count++;
        }
    }
    
    pmm_total_pages = pmm_max_addr / PAGE_SIZE;
    pmm_bitmap_size = ALIGN_UP(pmm_total_pages / 8, PAGE_SIZE);
    
    /* Find a place for the bitmap in usable memory */
    uint64_t bitmap_phys = 0;
    for (int i = 0; i < pmm_region_count; i++) {
        if (pmm_regions[i].type == LIMINE_MEMMAP_USABLE &&
            pmm_regions[i].length >= pmm_bitmap_size) {
            bitmap_phys = pmm_regions[i].base;
            /* Reserve this region for bitmap */
            pmm_regions[i].base += pmm_bitmap_size;
            pmm_regions[i].length -= pmm_bitmap_size;
            break;
        }
    }
    
    if (!bitmap_phys) {
        panic("No space for PMM bitmap");
    }
    
    /* Map bitmap into higher half */
    pmm_bitmap = (uint64_t*)(HIGHER_HALF_BASE + bitmap_phys);
    
    /* Initialize bitmap - mark all pages as used */
    memset(pmm_bitmap, 0xFF, pmm_bitmap_size);
    
    /* Mark usable pages as free */
    for (int i = 0; i < pmm_region_count; i++) {
        if (pmm_regions[i].type == LIMINE_MEMMAP_USABLE) {
            pmm_free_region(pmm_regions[i].base, pmm_regions[i].length);
        }
    }
    
    /* Reserve kernel pages */
    extern char kernel_end[];
    uint64_t kernel_phys = (uint64_t)kernel_end - HIGHER_HALF_BASE;
    pmm_reserve_region(0, kernel_phys + PAGE_SIZE);
    
    /* Reserve bitmap pages */
    pmm_reserve_region(bitmap_phys, pmm_bitmap_size);
    
    kinfo("PMM: %lu pages total, %lu free (%lu MiB)",
          pmm_total_pages, pmm_free_pages, pmm_free_pages * PAGE_SIZE / 1024 / 1024);
}

void pmm_free_region(uint64_t base, uint64_t length) {
    uint64_t start_page = ALIGN_UP(base, PAGE_SIZE) / PAGE_SIZE;
    uint64_t end_page = (base + length) / PAGE_SIZE;
    
    for (uint64_t page = start_page; page < end_page; page++) {
        if (page < pmm_total_pages) {
            uint64_t idx = page / 64;
            uint64_t bit = page % 64;
            if (pmm_bitmap[idx] & (1ULL << bit)) {
                pmm_bitmap[idx] &= ~(1ULL << bit);
                pmm_free_pages++;
            }
        }
    }
}

void pmm_reserve_region(uint64_t base, uint64_t length) {
    uint64_t start_page = ALIGN_UP(base, PAGE_SIZE) / PAGE_SIZE;
    uint64_t end_page = ALIGN_UP(base + length, PAGE_SIZE) / PAGE_SIZE;
    
    for (uint64_t page = start_page; page < end_page; page++) {
        if (page < pmm_total_pages) {
            uint64_t idx = page / 64;
            uint64_t bit = page % 64;
            if (!(pmm_bitmap[idx] & (1ULL << bit))) {
                pmm_bitmap[idx] |= (1ULL << bit);
                pmm_free_pages--;
            }
        }
    }
}
void* pmm_alloc_page(void) {
    for (uint64_t idx = 0; idx < pmm_total_pages / 64; idx++) {
        if (pmm_bitmap[idx] != UINT64_MAX) {
            uint64_t bits = ~pmm_bitmap[idx];
            uint64_t bit = __builtin_ctzll(bits);
            uint64_t page = idx * 64 + bit;
            
            if (page < pmm_total_pages) {
                pmm_bitmap[idx] |= (1ULL << bit);
                pmm_free_pages--;
                return (void*)(page * PAGE_SIZE);
            }
        }
    }
    return NULL;
}

void* pmm_alloc_pages(size_t count) {
    if (count == 0) return NULL;
    if (count == 1) return pmm_alloc_page();
    
    for (uint64_t idx = 0; idx < pmm_total_pages / 64; idx++) {
        uint64_t consecutive = 0;
        for (int bit = 0; bit < 64; bit++) {
            if (!(pmm_bitmap[idx] & (1ULL << bit))) {
                consecutive++;
                if (consecutive == count) {
                    uint64_t start_page = idx * 64 + bit - count + 1;
                    for (size_t i = 0; i < count; i++) {
                        uint64_t p = start_page + i;
                        pmm_bitmap[p / 64] |= (1ULL << (p % 64));
                    }
                    pmm_free_pages -= count;
                    return (void*)(start_page * PAGE_SIZE);
                }
            } else {
                consecutive = 0;
            }
        }
    }
    return NULL;
}

void pmm_free_page(void* phys_addr) {
    uint64_t page = (uint64_t)phys_addr / PAGE_SIZE;
    if (page < pmm_total_pages) {
        uint64_t idx = page / 64;
        uint64_t bit = page % 64;
        if (pmm_bitmap[idx] & (1ULL << bit)) {
            pmm_bitmap[idx] &= ~(1ULL << bit);
            pmm_free_pages++;
        }
    }
}

void pmm_free_pages(void* phys_addr, size_t count) {
    for (size_t i = 0; i < count; i++) {
        pmm_free_page((void*)((uint64_t)phys_addr + i * PAGE_SIZE));
    }
}

uint64_t pmm_get_free_pages(void) {
    return pmm_free_pages;
}

uint64_t pmm_get_total_pages(void) {
    return pmm_total_pages;
}