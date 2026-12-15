/* Userspace Support */

#include <kernel.h>

/* ELF parsing for loading userspace programs */
#define ELF_MAGIC 0x464C457F
#define ELF_CLASS_64 2
#define ELF_DATA_LSB 1
#define ELF_TYPE_EXEC 2
#define ELF_MACHINE_X86_64 0x3E

struct elf_header {
    uint32_t magic;
    uint8_t  class;
    uint8_t  data;
    uint8_t  version;
    uint8_t  osabi;
    uint8_t  abiversion;
    uint16_t pad;
    uint16_t type;
    uint16_t machine;
    uint32_t version2;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint32_t flags;
    uint16_t ehsize;
    uint16_t phentsize;
    uint16_t phnum;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;
};

struct elf_phdr {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t vaddr;
    uint64_t paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t align;
};

#define PT_LOAD 1
#define PF_X    1
#define PF_W    2
#define PF_R    4

/* Load ELF program into user address space */
int userspace_load_elf(process_t* proc, void* elf_data, uint64_t* entry_point, uint64_t* user_stack) {
    struct elf_header* hdr = (struct elf_header*)elf_data;
    
    if (hdr->magic != ELF_MAGIC) return -1;
    if (hdr->class != ELF_CLASS_64) return -1;
    if (hdr->type != ELF_TYPE_EXEC) return -1;
    if (hdr->machine != ELF_MACHINE_X86_64) return -1;
    
    uint64_t* pml4 = proc->page_directory;
    
    /* Load program headers */
    for (int i = 0; i < hdr->phnum; i++) {
        struct elf_phdr* phdr = (struct elf_phdr*)((uint8_t*)elf_data + hdr->phoff + i * hdr->phentsize);
        
        if (phdr->type != PT_LOAD) continue;
        
        uint64_t vaddr = phdr->vaddr;
        uint64_t memsz = phdr->memsz;
        uint64_t filesz = phdr->filesz;
        uint64_t offset = phdr->offset;
        uint64_t flags = PTE_PRESENT | PTE_USER;
        
        if (phdr->flags & PF_W) flags |= PTE_WRITE;
        if (!(phdr->flags & PF_X)) flags |= PTE_NX;
        
        uint64_t start_page = ALIGN_DOWN(vaddr, PAGE_SIZE);
        uint64_t end_page = ALIGN_UP(vaddr + memsz, PAGE_SIZE);
        
        for (uint64_t page = start_page; page < end_page; page += PAGE_SIZE) {
            void* phys = pmm_alloc_page();
            if (!phys) return -1;
            
            uint64_t file_offset = page - vaddr + offset;
            uint64_t copy_size = PAGE_SIZE;
            
            if (page + PAGE_SIZE > vaddr + filesz) {
                copy_size = (vaddr + filesz > page) ? vaddr + filesz - page : 0;
            }
            
            if (copy_size > 0) {
                memcpy(phys_to_virt((uint64_t)phys), (uint8_t*)elf_data + file_offset, copy_size);
            }
            if (copy_size < PAGE_SIZE) {
                memset((uint8_t*)phys_to_virt((uint64_t)phys) + copy_size, 0, PAGE_SIZE - copy_size);
            }
            
            vmm_map_page(pml4, page, (uint64_t)phys, flags);
        }
    }
    
    *entry_point = hdr->entry;
    
    /* Allocate user stack */
    uint64_t stack_top = VMM_USER_END - 0x1000;  /* Top of user space */
    uint64_t stack_bottom = stack_top - USER_STACK_SIZE;
    
    for (uint64_t page = stack_bottom; page < stack_top; page += PAGE_SIZE) {
        void* phys = pmm_alloc_page();
        if (!phys) return -1;
        vmm_map_page(pml4, page, (uint64_t)phys, PTE_PRESENT | PTE_WRITE | PTE_USER | PTE_NX);
    }
    
    *user_stack = stack_top;
    
    return 0;
}

/* Execute a program */
int userspace_exec(process_t* proc, const char* path, char* const argv[], char* const envp[]) {
    /* Open file */
    int fd = vfs_open_path(path, 0);
    if (fd < 0) return -1;
    
    /* Read file into memory */
    vnode_t* vnode = fd_table[fd]->vnode;
    uint64_t size = vnode->size;
    void* elf_data = kmalloc(size);
    if (!elf_data) { vfs_close_fd(fd); return -1; }
    
    int ret = vfs_read_fd(fd, elf_data, size);
    vfs_close_fd(fd);
    
    if (ret != size) { kfree(elf_data); return -1; }
    
    /* Load ELF */
    uint64_t entry, stack;
    ret = userspace_load_elf(proc, elf_data, &entry, &stack);
    kfree(elf_data);
    
    if (ret < 0) return -1;
    
    /* Create user thread */
    thread_t* thread = sched_create_user_thread(proc, entry, stack);
    if (!thread) return -1;
    
    /* Copy arguments to user stack */
    /* TODO: Implement argument passing */
    
    return 0;
}

/* Initialize userspace support */
void userspace_init(void) {
    kinfo("Initializing userspace support...");
    kinfo("Userspace initialized");
}