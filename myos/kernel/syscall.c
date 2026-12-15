/* System Call Interface */

#include <kernel.h>

/* Syscall numbers */
#define SYS_EXIT        0
#define SYS_READ        1
#define SYS_WRITE       2
#define SYS_OPEN        3
#define SYS_CLOSE       4
#define SYS_SEEK        5
#define SYS_FORK        6
#define SYS_EXECVE      7
#define SYS_WAITPID     8
#define SYS_GETPID      9
#define SYS_SLEEP       10
#define SYS_YIELD       11
#define SYS_MMAP        12
#define SYS_MUNMAP      13
#define SYS_SBRK        14
#define SYS_GETCWD      15
#define SYS_CHDIR       16
#define SYS_MKDIR       17
#define SYS_RMDIR       18
#define SYS_UNLINK      19
#define SYS_STAT        20
#define SYS_IOCTL       21
#define SYS_GETTIME     22

typedef int64_t (*syscall_func_t)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);

static syscall_func_t syscall_table[SYSCALL_MAX];

/* Syscall implementations */
static int64_t sys_exit(uint64_t status, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    sched_exit((int)status);
    return 0;
}

static int64_t sys_read(uint64_t fd, uint64_t buf, uint64_t count, uint64_t a4, uint64_t a5, uint64_t a6) {
    return vfs_read_fd((int)fd, (void*)buf, (size_t)count);
}

static int64_t sys_write(uint64_t fd, uint64_t buf, uint64_t count, uint64_t a4, uint64_t a5, uint64_t a6) {
    return vfs_write_fd((int)fd, (const void*)buf, (size_t)count);
}

static int64_t sys_open(uint64_t path, uint64_t flags, uint64_t mode, uint64_t a4, uint64_t a5, uint64_t a6) {
    return vfs_open_path((const char*)path, (int)flags);
}

static int64_t sys_close(uint64_t fd, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return vfs_close_fd((int)fd);
}

static int64_t sys_seek(uint64_t fd, uint64_t offset, uint64_t whence, uint64_t a4, uint64_t a5, uint64_t a6) {
    return vfs_seek_fd((int)fd, offset, (int)whence);
}

static int64_t sys_fork(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_execve(uint64_t path, uint64_t argv, uint64_t envp, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_waitpid(uint64_t pid, uint64_t status, uint64_t options, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_getpid(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    process_t* proc = sched_get_current_process();
    return proc ? proc->pid : 0;
}

static int64_t sys_sleep(uint64_t ms, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
static int64_t sys_mmap(uint64_t addr, uint64_t len, uint64_t prot, uint64_t flags, uint64_t fd, uint64_t offset) {
    return -1;
}

static int64_t sys_munmap(uint64_t addr, uint64_t len, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_sbrk(uint64_t increment, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    process_t* proc = sched_get_current_process();
    if (!proc) return -1;
    uint64_t old_heap_end = (uint64_t)proc->heap_end;
    proc->heap_end = (void*)(old_heap_end + increment);
    return old_heap_end;
}

static int64_t sys_getcwd(uint64_t buf, uint64_t size, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_chdir(uint64_t path, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_mkdir(uint64_t path, uint64_t mode, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_rmdir(uint64_t path, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_unlink(uint64_t path, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_stat(uint64_t path, uint64_t buf, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_ioctl(uint64_t fd, uint64_t request, uint64_t arg, uint64_t a4, uint64_t a5, uint64_t a6) {
    return -1;
}

static int64_t sys_gettime(uint64_t sec, uint64_t nsec, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    uint64_t ticks = sched_get_ticks();
    *((uint64_t*)sec) = ticks / 1000;
    *((uint64_t*)nsec) = (ticks % 1000) * 1000000;
    return 0;
}

void syscall_init(void) {
    kinfo("Initializing syscalls...");
    memset(syscall_table, 0, sizeof(syscall_table));
    
    syscall_table[SYS_EXIT]      = sys_exit;
    syscall_table[SYS_READ]      = sys_read;
    syscall_table[SYS_WRITE]     = sys_write;
    syscall_table[SYS_OPEN]      = sys_open;
    syscall_table[SYS_CLOSE]     = sys_close;
    syscall_table[SYS_SEEK]      = sys_seek;
    syscall_table[SYS_FORK]      = sys_fork;
    syscall_table[SYS_EXECVE]    = sys_execve;
    syscall_table[SYS_WAITPID]   = sys_waitpid;
    syscall_table[SYS_GETPID]    = sys_getpid;
    syscall_table[SYS_SLEEP]     = sys_sleep;
    syscall_table[SYS_YIELD]     = sys_yield;
    syscall_table[SYS_MMAP]      = sys_mmap;
    syscall_table[SYS_MUNMAP]    = sys_munmap;
    syscall_table[SYS_SBRK]      = sys_sbrk;
    syscall_table[SYS_GETCWD]    = sys_getcwd;
    syscall_table[SYS_CHDIR]     = sys_chdir;
    syscall_table[SYS_MKDIR]     = sys_mkdir;
    syscall_table[SYS_RMDIR]     = sys_rmdir;
    syscall_table[SYS_UNLINK]    = sys_unlink;
    syscall_table[SYS_STAT]      = sys_stat;
    syscall_table[SYS_IOCTL]     = sys_ioctl;
    syscall_table[SYS_GETTIME]   = sys_gettime;
    
    kinfo("Syscalls initialized");
}

int64_t syscall_dispatch(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5) {
    if (num >= SYSCALL_MAX || !syscall_table[num]) {
        kwarn("Invalid syscall: %lu", num);
        return -1;
    }
    return syscall_table[num](a1, a2, a3, a4, a5, 0);
}
    sched_sleep(ms);
    return 0;
}

static int64_t sys_yield(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    sched_yield();
    return 0;
}