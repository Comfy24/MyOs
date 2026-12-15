#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>

/* Kernel version */
#define KERNEL_VERSION "0.1.0"
#define KERNEL_NAME "MyOS"

/* Memory constants */
#define PAGE_SIZE 4096
#define PAGE_SHIFT 12
#define PAGE_MASK (~(PAGE_SIZE - 1))

#define KERNEL_BASE 0xFFFF800000000000
#define KERNEL_OFFSET 0xFFFF800000000000
#define HIGHER_HALF_BASE 0xFFFF800000000000

/* Physical memory manager */
#define PMM_MAX_REGIONS 256

/* Virtual memory manager */
#define VMM_KERNEL_HEAP_START 0xFFFF800010000000
#define VMM_KERNEL_HEAP_SIZE  0x40000000  /* 1 GiB */
#define VMM_USER_START        0x0000000000000000
#define VMM_USER_END          0x00007FFFFFFFFFFF

/* Scheduler */
#define MAX_THREADS 256
#define KERNEL_STACK_SIZE 0x4000  /* 16 KiB per thread */
#define USER_STACK_SIZE   0x100000 /* 1 MiB default */

/* Syscalls */
#define SYSCALL_MAX 256

/* VFS */
#define MAX_PATH 256
#define MAX_FS 16
#define MAX_OPEN_FILES 128

/* Thread states */
typedef enum {
    THREAD_STATE_UNUSED = 0,
    THREAD_STATE_READY,
    THREAD_STATE_RUNNING,
    THREAD_STATE_BLOCKED,
    THREAD_STATE_SLEEPING,
    THREAD_STATE_ZOMBIE
} thread_state_t;

/* Process structure */
typedef struct process {
    int pid;
    int ppid;
    char name[32];
    void* page_directory;
    void* heap_start;
    void* heap_end;
    struct process* next;
} process_t;

/* Thread structure */
typedef struct thread {
    int tid;
    process_t* process;
    thread_state_t state;
    uint64_t rsp;
    uint64_t rip;
    uint64_t rflags;
    uint64_t registers[15];
    uint64_t kernel_stack;
    uint64_t user_stack;
    uint64_t wake_time;
    struct thread* next;
    struct thread* prev;
} thread_t;

/* File descriptor */
typedef struct fd {
    int fd_num;
    struct vnode* vnode;
    uint64_t offset;
    int flags;
    struct fd* next;
} fd_t;
/* VFS vnode */
typedef struct vnode {
    char name[MAX_PATH];
    uint32_t inode;
    uint32_t mode;
    uint32_t uid;
    uint32_t gid;
    uint64_t size;
    uint64_t atime;
    uint64_t mtime;
    uint64_t ctime;
    struct vnode* parent;
    struct vnode* children;
    struct vnode* next;
    struct vnode_ops* ops;
    void* fs_private;
} vnode_t;

struct vnode_ops {
    int (*read)(vnode_t*, void*, uint64_t, uint64_t);
    int (*write)(vnode_t*, const void*, uint64_t, uint64_t);
    int (*open)(vnode_t*, int);
    int (*close)(vnode_t*);
    int (*readdir)(vnode_t*, uint64_t, void*);
    int (*lookup)(vnode_t*, const char*, vnode_t**);
    int (*create)(vnode_t*, const char*, uint32_t, vnode_t**);
    int (*unlink)(vnode_t*, const char*);
    int (*mkdir)(vnode_t*, const char*, uint32_t);
    int (*rmdir)(vnode_t*, const char*);
};

/* Filesystem */
typedef struct filesystem {
    char name[32];
    vnode_t* root;
    int (*mount)(const char*, vnode_t**);
    int (*unmount)(vnode_t*);
    struct filesystem* next;
} filesystem_t;

/* Memory map entry (Limine) */
typedef struct limine_memmap_entry {
    uint64_t base;
    uint64_t length;
    uint64_t type;
} limine_memmap_entry_t;

/* Limine boot info */
extern struct limine_base_rev_response* boot_info_base_rev;
extern struct limine_memmap_response* boot_info_memmap;
extern struct limine_kernel_address_response* boot_info_kernel_addr;
extern struct limine_rsdp_response* boot_info_rsdp;
extern struct limine_module_response* boot_info_module;
extern struct limine_framebuffer_response* boot_info_framebuffer;

/* Kernel entry */
void kmain(void);

/* Panic */
void panic(const char* fmt, ...);
void assert(bool condition, const char* msg);

/* Logging */
#define LOG_DEBUG 0
#define LOG_INFO  1
#define LOG_WARN  2
#define LOG_ERROR 3

void klog(int level, const char* fmt, ...);
#define kdebug(fmt, ...) klog(LOG_DEBUG, fmt, ##__VA_ARGS__)
#define kinfo(fmt, ...)  klog(LOG_INFO,  fmt, ##__VA_ARGS__)
#define kwarn(fmt, ...)  klog(LOG_WARN,  fmt, ##__VA_ARGS__)
#define kerror(fmt, ...) klog(LOG_ERROR, fmt, ##__VA_ARGS__)

/* Utility */
static inline void* memset(void* dst, int val, size_t n) {
    uint8_t* p = dst;
    while (n--) *p++ = val;
    return dst;
}

static inline void* memcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = dst;
    const uint8_t* s = src;
    while (n--) *d++ = *s++;
    return dst;
}
static inline int memcmp(const void* a, const void* b, size_t n) {
    const uint8_t* p = a;
    const uint8_t* q = b;
    while (n--) {
        if (*p != *q) return *p - *q;
        p++; q++;
    }
    return 0;
}

static inline int strcmp(const char* a, const char* b) {
    while (*a && *a == *b) { a++; b++; }
    return *(uint8_t*)a - *(uint8_t*)b;
}

static inline int strncmp(const char* a, const char* b, size_t n) {
    while (n && *a && *a == *b) { a++; b++; n--; }
    return n ? *(uint8_t*)a - *(uint8_t*)b : 0;
}

static inline size_t strlen(const char* s) {
    size_t n = 0;
    while (*s++) n++;
    return n;
}

static inline char* strcpy(char* dst, const char* src) {
    char* d = dst;
    while ((*d++ = *src++));
    return dst;
}

static inline char* strncpy(char* dst, const char* src, size_t n) {
    char* d = dst;
    while (n && (*d++ = *src++)) n--;
    while (n--) *d++ = 0;
    return dst;
}

/* Atomic operations */
static inline uint64_t atomic_fetch_add(uint64_t* ptr, uint64_t val) {
    uint64_t result;
    asm volatile("lock xadd %0, %1" : "=r"(result), "=m"(*ptr) : "0"(val) : "memory");
    return result;
}

static inline uint64_t atomic_fetch_sub(uint64_t* ptr, uint64_t val) {
    return atomic_fetch_add(ptr, -val);
}

static inline bool atomic_cas(uint64_t* ptr, uint64_t old_val, uint64_t new_val) {
    uint8_t result;
    asm volatile("lock cmpxchg %2, %1; setz %0"
                 : "=q"(result), "=m"(*ptr)
                 : "r"(new_val), "m"(*ptr), "a"(old_val)
                 : "memory");
    return result;
}

static inline void memory_barrier(void) {
    asm volatile("mfence" ::: "memory");
}

static inline void compiler_barrier(void) {
    asm volatile("" ::: "memory");
}

/* CPU control */
static inline void cpu_halt(void) {
    asm volatile("hlt");
}

static inline void cpu_pause(void) {
    asm volatile("pause");
}

static inline void cpu_enable_interrupts(void) {
    asm volatile("sti");
}

static inline void cpu_disable_interrupts(void) {
    asm volatile("cli");
}

static inline uint64_t cpu_read_tsc(void) {
    uint64_t tsc;
    asm volatile("rdtsc" : "=A"(tsc));
    return tsc;
}

static inline uint64_t cpu_read_cr3(void) {
    uint64_t cr3;
    asm volatile("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

static inline void cpu_write_cr3(uint64_t cr3) {
    asm volatile("mov %0, %%cr3" :: "r"(cr3) : "memory");
}

static inline uint64_t cpu_read_cr0(void) {
    uint64_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    return cr0;
}

static inline void cpu_write_cr0(uint64_t cr0) {
    asm volatile("mov %0, %%cr0" :: "r"(cr0) : "memory");
}

static inline uint64_t cpu_read_cr4(void) {
    uint64_t cr4;
    asm volatile("mov %%cr4, %0" : "=r"(cr4));
    return cr4;
}

static inline void cpu_write_cr4(uint64_t cr4) {
    asm volatile("mov %0, %%cr4" :: "r"(cr4) : "memory");
}

/* IO ports */
static inline void outb(uint16_t port, uint8_t val) {
    asm volatile("outb %0, %1" :: "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t val;
    asm volatile("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outw(uint16_t port, uint16_t val) {
    asm volatile("outw %0, %1" :: "a"(val), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t val;
    asm volatile("inw %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outl(uint16_t port, uint32_t val) {
    asm volatile("outl %0, %1" :: "a"(val), "Nd"(port));
}

static inline uint32_t inl(uint16_t port) {
    uint32_t val;
    asm volatile("inl %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

/* IO wait */
static inline void io_wait(void) {
    asm volatile("outb %%al, $0x80" :: "a"(0));
}

/* Memory alignment */
#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))
#define ALIGN_DOWN(x, a) ((x) & ~((a) - 1))
#define IS_ALIGNED(x, a) (((x) & ((a) - 1)) == 0)

/* Container of macro */
#define container_of(ptr, type, member) \
    ((type*)((char*)(ptr) - offsetof(type, member)))

#endif /* KERNEL_H */