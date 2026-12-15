/* Kernel Heap Allocator */

#include <kernel.h>

/* Heap block header */
struct heap_block {
    size_t size;
    bool free;
    struct heap_block* next;
    struct heap_block* prev;
    uint32_t magic;
};

#define HEAP_MAGIC 0xDEADBEEF
#define HEAP_MIN_BLOCK_SIZE 32

static struct heap_block* heap_start = NULL;
static struct heap_block* heap_end = NULL;
static uint64_t heap_virtual_start = VMM_KERNEL_HEAP_START;
static uint64_t heap_virtual_end = VMM_KERNEL_HEAP_START;
static uint64_t heap_max = VMM_KERNEL_HEAP_START + VMM_KERNEL_HEAP_SIZE;
void heap_init(void) {
    kinfo("Initializing kernel heap...");
    
    uint64_t* pml4 = vmm_get_kernel_pml4();
    vmm_map_page(pml4, heap_virtual_start, (uint64_t)pmm_alloc_page(), PTE_PRESENT | PTE_WRITE | PTE_NX);
    
    heap_start = (struct heap_block*)heap_virtual_start;
    heap_start->size = PAGE_SIZE - sizeof(struct heap_block);
    heap_start->free = true;
    heap_start->next = NULL;
    heap_start->prev = NULL;
    heap_start->magic = HEAP_MAGIC;
    
    heap_end = heap_start;
    heap_virtual_end = heap_virtual_start + PAGE_SIZE;
    
    kinfo("Heap initialized at 0x%p - 0x%p", heap_start, (void*)heap_virtual_end);
}

void* kmalloc(size_t size) {
    if (size == 0) return NULL;
    size = ALIGN_UP(size, 16);
    
    struct heap_block* block = heap_start;
    while (block) {
        if (block->free && block->size >= size) {
            if (block->size >= size + sizeof(struct heap_block) + HEAP_MIN_BLOCK_SIZE) {
                struct heap_block* new_block = (struct heap_block*)((uint8_t*)block + sizeof(struct heap_block) + size);
                new_block->size = block->size - size - sizeof(struct heap_block);
                new_block->free = true;
                new_block->next = block->next;
                new_block->prev = block;
                new_block->magic = HEAP_MAGIC;
                
                if (block->next) block->next->prev = new_block;
                else heap_end = new_block;
                
                block->next = new_block;
                block->size = size;
            }
            block->free = false;
            return (uint8_t*)block + sizeof(struct heap_block);
        }
        block = block->next;
    }
    
    return heap_expand_and_alloc(size);
}

void* kcalloc(size_t count, size_t size) {
    size_t total = count * size;
    void* ptr = kmalloc(total);
    if (ptr) memset(ptr, 0, total);
    return ptr;
}

void* krealloc(void* ptr, size_t size) {
    if (!ptr) return kmalloc(size);
    if (size == 0) { kfree(ptr); return NULL; }
    
    struct heap_block* block = (struct heap_block*)((uint8_t*)ptr - sizeof(struct heap_block));
    if (block->magic != HEAP_MAGIC) panic("Heap corruption in krealloc");
    
    size = ALIGN_UP(size, 16);
    
    if (block->size >= size) {
        if (block->size >= size + sizeof(struct heap_block) + HEAP_MIN_BLOCK_SIZE) {
            struct heap_block* new_block = (struct heap_block*)((uint8_t*)block + sizeof(struct heap_block) + size);
            new_block->size = block->size - size - sizeof(struct heap_block);
            new_block->free = true;
            new_block->next = block->next;
            new_block->prev = block;
            new_block->magic = HEAP_MAGIC;
            
            if (block->next) block->next->prev = new_block;
            else heap_end = new_block;
            
            block->next = new_block;
            block->size = size;
        }
        return ptr;
    }
    
    if (block->next && block->next->free && 
        block->size + sizeof(struct heap_block) + block->next->size >= size) {
        struct heap_block* next = block->next;
        block->size += sizeof(struct heap_block) + next->size;
        block->next = next->next;
        if (next->next) next->next->prev = block;
        else heap_end = block;
        
        if (block->size >= size + sizeof(struct heap_block) + HEAP_MIN_BLOCK_SIZE) {
            struct heap_block* new_block = (struct heap_block*)((uint8_t*)block + sizeof(struct heap_block) + size);
            new_block->size = block->size - size - sizeof(struct heap_block);
            new_block->free = true;
            new_block->next = block->next;
            new_block->prev = block;
            new_block->magic = HEAP_MAGIC;
            
            if (block->next) block->next->prev = new_block;
            else heap_end = new_block;
            
            block->next = new_block;
            block->size = size;
        }
        return ptr;
    }
    
    void* new_ptr = kmalloc(size);
    if (new_ptr) { memcpy(new_ptr, ptr, block->size); kfree(ptr); }
    return new_ptr;
}

void kfree(void* ptr) {
    if (!ptr) return;
    
    struct heap_block* block = (struct heap_block*)((uint8_t*)ptr - sizeof(struct heap_block));
    if (block->magic != HEAP_MAGIC) panic("Heap corruption in kfree");
    
    block->free = true;
    
    if (block->prev && block->prev->free) {
        block->prev->size += sizeof(struct heap_block) + block->size;
        block->prev->next = block->next;
        if (block->next) block->next->prev = block->prev;
        else heap_end = block->prev;
        block = block->prev;
    }
    
    if (block->next && block->next->free) {
        block->size += sizeof(struct heap_block) + block->next->size;
        block->next = block->next->next;
        if (block->next) block->next->prev = block;
        else heap_end = block;
    }
}
static void* heap_expand_and_alloc(size_t size) {
    while (heap_virtual_end + PAGE_SIZE <= heap_max) {
        void* phys = pmm_alloc_page();
        if (!phys) return NULL;
        
        uint64_t* pml4 = vmm_get_kernel_pml4();
        vmm_map_page(pml4, heap_virtual_end, (uint64_t)phys, PTE_PRESENT | PTE_WRITE | PTE_NX);
        
        struct heap_block* new_block = (struct heap_block*)heap_virtual_end;
        new_block->size = PAGE_SIZE - sizeof(struct heap_block);
        new_block->free = true;
        new_block->next = NULL;
        new_block->prev = heap_end;
        new_block->magic = HEAP_MAGIC;
        
        heap_end->next = new_block;
        heap_end = new_block;
        heap_virtual_end += PAGE_SIZE;
    }
    
    return kmalloc(size);
}

void heap_debug(void) {
    struct heap_block* block = heap_start;
    size_t total_free = 0, total_used = 0, count = 0;
    
    kinfo("Heap status:");
    while (block) {
        if (block->magic != HEAP_MAGIC) {
            kerror("  Block %zu: CORRUPTED!", count);
            break;
        }
        if (block->free) {
            kinfo("  Block %zu: FREE, size=%zu", count, block->size);
            total_free += block->size;
        } else {
            kinfo("  Block %zu: USED, size=%zu", count, block->size);
            total_used += block->size;
        }
        count++;
        block = block->next;
    }
    kinfo("  Total: %zu blocks, %zu bytes free, %zu bytes used", count, total_free, total_used);
}