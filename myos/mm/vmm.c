/* Virtual Memory Manager (VMM) - x86_64 4-level paging */

#include <kernel.h>

/* Page table entry flags */
#define PTE_PRESENT    0x001
#define PTE_WRITE      0x002
#define PTE_USER       0x004
#define PTE_WRITETHROUGH 0x008
#define PTE_NOCACHE    0x010
#define PTE_ACCESSED   0x020
#define PTE_DIRTY      0x040
#define PTE_HUGE       0x080
#define PTE_GLOBAL     0x100
#define PTE_NX         0x8000000000000000ULL

/* CR4 flags */
#define CR4_PAE        0x00000020
#define CR4_PGE        0x00000080
#define CR4_PCIDE      0x00001000
#define CR4_SMEP       0x00100000
#define CR4_SMAP       0x00200000
#define CR4_PKE        0x00400000

/* EFER flags */
#define EFER_NXE       0x800

static uint64_t* kernel_pml4 = NULL;
static uint64_t kernel_pml4_phys = 0;

/* Get physical address from higher half virtual */
static inline uint64_t virt_to_phys(void* virt) {
    return (uint64_t)virt - HIGHER_HALF_BASE;
}

/* Get higher half virtual from physical */
static inline void* phys_to_virt(uint64_t phys) {
    return (void*)(phys + HIGHER_HALF_BASE);
}

/* Get page table entry for a virtual address */
static uint64_t* vmm_get_pte(uint64_t* pml4, uint64_t vaddr, bool create) {
    uint64_t pml4_idx = (vaddr >> 39) & 0x1FF;
    uint64_t pdpt_idx = (vaddr >> 30) & 0x1FF;
    uint64_t pd_idx   = (vaddr >> 21) & 0x1FF;
    uint64_t pt_idx   = (vaddr >> 12) & 0x1FF;
    
    /* PML4 entry */
    uint64_t* pml4e = &pml4[pml4_idx];
    if (!(*pml4e & PTE_PRESENT)) {
        if (!create) return NULL;
        void* phys = pmm_alloc_page();
        if (!phys) return NULL;
        memset(phys_to_virt((uint64_t)phys), 0, PAGE_SIZE);
        *pml4e = (uint64_t)phys | PTE_PRESENT | PTE_WRITE;
    }
    uint64_t* pdpt = phys_to_virt(*pml4e & ~0xFFF);
    
    /* PDPT entry */
    uint64_t* pdpte = &pdpt[pdpt_idx];
    if (!(*pdpte & PTE_PRESENT)) {
        if (!create) return NULL;
        void* phys = pmm_alloc_page();
        if (!phys) return NULL;
        memset(phys_to_virt((uint64_t)phys), 0, PAGE_SIZE);
        *pdpte = (uint64_t)phys | PTE_PRESENT | PTE_WRITE;
    }
    uint64_t* pd = phys_to_virt(*pdpte & ~0xFFF);
    
    /* PD entry */
    uint64_t* pde = &pd[pd_idx];
    if (!(*pde & PTE_PRESENT)) {
        if (!create) return NULL;
        void* phys = pmm_alloc_page();
        if (!phys) return NULL;
        memset(phys_to_virt((uint64_t)phys), 0, PAGE_SIZE);
        *pde = (uint64_t)phys | PTE_PRESENT | PTE_WRITE;
    }
    uint64_t* pt = phys_to_virt(*pde & ~0xFFF);
    
    /* PT entry */
    return &pt[pt_idx];
}
void vmm_init(void) {
    kinfo("Initializing VMM...");
    
    /* Enable NXE bit in EFER */
    uint64_t efer;
    asm volatile("rdmsr" : "=A"(efer) : "c"(0xC0000080));
    efer |= EFER_NXE;
    asm volatile("wrmsr" :: "c"(0xC0000080), "A"(efer));
    
    /* Enable CR4.PAE, CR4.PGE, CR4.SMEP, CR4.SMAP */
    uint64_t cr4 = cpu_read_cr4();
    cr4 |= CR4_PAE | CR4_PGE | CR4_SMEP | CR4_SMAP;
    cpu_write_cr4(cr4);
    
    /* Get current PML4 (from bootloader) */
    kernel_pml4_phys = cpu_read_cr3();
    kernel_pml4 = phys_to_virt(kernel_pml4_phys);
    
    /* Map higher half kernel pages identity */
    /* This is already done by Limine */
    
    /* Map kernel heap region */
    for (uint64_t addr = VMM_KERNEL_HEAP_START; 
         addr < VMM_KERNEL_HEAP_START + VMM_KERNEL_HEAP_SIZE; 
         addr += PAGE_SIZE) {
        uint64_t* pte = vmm_get_pte(kernel_pml4, addr, true);
        if (pte) {
            void* phys = pmm_alloc_page();
            if (phys) {
                *pte = (uint64_t)phys | PTE_PRESENT | PTE_WRITE | PTE_NX;
            }
        }
    }
    
    kinfo("VMM initialized, kernel PML4 at 0x%p", kernel_pml4_phys);
}

void vmm_map_page(uint64_t* pml4, uint64_t vaddr, uint64_t paddr, uint64_t flags) {
    uint64_t* pte = vmm_get_pte(pml4, vaddr, true);
    if (pte) {
        *pte = (paddr & ~0xFFF) | flags | PTE_PRESENT;
        asm volatile("invlpg %0" :: "m"(*(char*)vaddr) : "memory");
    }
}

void vmm_unmap_page(uint64_t* pml4, uint64_t vaddr) {
    uint64_t* pte = vmm_get_pte(pml4, vaddr, false);
    if (pte && (*pte & PTE_PRESENT)) {
        uint64_t phys = *pte & ~0xFFF;
        *pte = 0;
        pmm_free_page((void*)phys);
        asm volatile("invlpg %0" :: "m"(*(char*)vaddr) : "memory");
    }
}

uint64_t vmm_get_physical(uint64_t* pml4, uint64_t vaddr) {
    uint64_t* pte = vmm_get_pte(pml4, vaddr, false);
    if (pte && (*pte & PTE_PRESENT)) {
        return (*pte & ~0xFFF) | (vaddr & 0xFFF);
    }
    return 0;
}

uint64_t* vmm_create_address_space(void) {
    void* phys = pmm_alloc_page();
    if (!phys) return NULL;
    
    uint64_t* pml4 = phys_to_virt((uint64_t)phys);
    memset(pml4, 0, PAGE_SIZE);
    
    /* Copy kernel mappings (higher half) */
    for (int i = 256; i < 512; i++) {
        pml4[i] = kernel_pml4[i];
    }
    
    return pml4;
}

void vmm_destroy_address_space(uint64_t* pml4) {
    if (!pml4 || pml4 == kernel_pml4) return;
    
    for (int pml4_idx = 0; pml4_idx < 256; pml4_idx++) {
        uint64_t pml4e = pml4[pml4_idx];
        if (!(pml4e & PTE_PRESENT)) continue;
        
        uint64_t* pdpt = phys_to_virt(pml4e & ~0xFFF);
        for (int pdpt_idx = 0; pdpt_idx < 512; pdpt_idx++) {
            uint64_t pdpte = pdpt[pdpt_idx];
            if (!(pdpte & PTE_PRESENT)) continue;
            
            uint64_t* pd = phys_to_virt(pdpte & ~0xFFF);
            for (int pd_idx = 0; pd_idx < 512; pd_idx++) {
                uint64_t pde = pd[pd_idx];
                if (!(pde & PTE_PRESENT)) continue;
                
                uint64_t* pt = phys_to_virt(pde & ~0xFFF);
                for (int pt_idx = 0; pt_idx < 512; pt_idx++) {
                    uint64_t pte = pt[pt_idx];
                    if (pte & PTE_PRESENT) {
                        pmm_free_page((void*)(pte & ~0xFFF));
                    }
                }
                pmm_free_page((void*)virt_to_phys(pt));
            }
            pmm_free_page((void*)virt_to_phys(pd));
        }
        pmm_free_page((void*)virt_to_phys(pdpt));
    }
    
    pmm_free_page((void*)virt_to_phys(pml4));
}

void vmm_switch_address_space(uint64_t* pml4) {
    uint64_t phys = virt_to_phys(pml4);
    cpu_write_cr3(phys);
}

uint64_t* vmm_get_kernel_pml4(void) {
    return kernel_pml4;
}