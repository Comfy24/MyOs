/* Init Program - First userspace process */

#include <stdint.h>
#include <stddef.h>

/* Syscall numbers */
#define SYS_WRITE 1
#define SYS_OPEN  3
#define SYS_CLOSE 4
#define SYS_EXIT  0
#define SYS_SLEEP 10

/* Syscall wrapper */
static inline int64_t syscall(int num, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5) {
    int64_t ret;
    asm volatile(
        "mov %1, %%rax\n"
        "mov %2, %%rdi\n"
        "mov %3, %%rsi\n"
        "mov %4, %%rdx\n"
        "mov %5, %%r10\n"
        "mov %6, %%r8\n"
        "mov %7, %%r9\n"
        "int $0x80\n"
        "mov %%rax, %0"
        : "=r"(ret)
        : "r"(num), "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5)
        : "rax", "rdi", "rsi", "rdx", "r10", "r8", "r9", "memory"
    );
    return ret;
}

static void puts(const char* s) {
    while (*s) {
        syscall(SYS_WRITE, 1, (uint64_t)s, 1, 0, 0, 0);
        s++;
    }
}

static void puthex(uint64_t val) {
    char buf[18];
    buf[0] = '0'; buf[1] = 'x';
    for (int i = 0; i < 16; i++) {
        int nibble = (val >> (60 - i * 4)) & 0xF;
        buf[2 + i] = nibble < 10 ? '0' + nibble : 'a' + nibble - 10;
    }
    buf[18] = '\0';
    puts(buf);
}

/* Main init function */
int main(void) {
    puts("\n=== MyOS Init ===\n");
    puts("Hello from userspace!\n");
    puts("PID: "); puthex(syscall(SYS_GETPID, 0,0,0,0,0,0)); puts("\n");
    
    puts("Mounting ramfs...\n");
    /* TODO: mount ramfs */
    
    puts("Starting shell...\n");
    /* TODO: spawn shell */
    
    while (1) {
        syscall(SYS_SLEEP, 1000, 0, 0, 0, 0, 0);
    }
    
    return 0;
}

/* Entry point */
void _start(void) {
    main();
    syscall(SYS_EXIT, 0, 0, 0, 0, 0, 0);
}