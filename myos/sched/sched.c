/* Scheduler - Preemptive Round-Robin with Priority */

#include <kernel.h>

/* Scheduler state */
static thread_t threads[MAX_THREADS];
static thread_t* current_thread = NULL;
static thread_t* idle_thread_ptr = NULL;
static thread_t* ready_list = NULL;
static thread_t* sleep_list = NULL;
static int next_tid = 1;
static int next_pid = 1;
static process_t* process_list = NULL;
static process_t* current_process = NULL;
static uint64_t scheduler_ticks = 0;
static bool scheduler_started = false;

/* Timer frequency */
#define TIMER_FREQ 1000
#define TICKS_PER_QUANTUM 10

/* Forward declarations */
static void schedule(void);
static void add_to_ready(thread_t* thread);
static void remove_from_ready(thread_t* thread);
static thread_t* pick_next_thread(void);

void sched_init(void) {
    kinfo("Initializing scheduler...");
    
    memset(threads, 0, sizeof(threads));
    
    /* Create idle thread */
    idle_thread_ptr = &threads[0];
    idle_thread_ptr->tid = 0;
    idle_thread_ptr->process = NULL;
    idle_thread_ptr->state = THREAD_STATE_READY;
    idle_thread_ptr->kernel_stack = (uint64_t)kmalloc(KERNEL_STACK_SIZE) + KERNEL_STACK_SIZE;
    idle_thread_ptr->user_stack = 0;
    idle_thread_ptr->rip = (uint64_t)idle_thread;
    idle_thread_ptr->rflags = 0x202;
    idle_thread_ptr->wake_time = 0;
    
    /* Create initial kernel process */
    current_process = (process_t*)kmalloc(sizeof(process_t));
    current_process->pid = next_pid++;
    current_process->ppid = 0;
    strcpy(current_process->name, "kernel");
    current_process->page_directory = vmm_get_kernel_pml4();
    current_process->heap_start = NULL;
    current_process->heap_end = NULL;
    current_process->next = process_list;
    process_list = current_process;
    
    /* Create main kernel thread */
    current_thread = &threads[1];
    current_thread->tid = next_tid++;
    current_thread->process = current_process;
    current_thread->state = THREAD_STATE_RUNNING;
    current_thread->kernel_stack = (uint64_t)kmalloc(KERNEL_STACK_SIZE) + KERNEL_STACK_SIZE;
    current_thread->user_stack = 0;
    current_thread->rip = 0;
    current_thread->rflags = 0x202;
    current_thread->wake_time = 0;
    
    add_to_ready(idle_thread_ptr);
    
    gdt_set_kernel_stack(current_thread->kernel_stack);
    
    scheduler_started = true;
    kinfo("Scheduler initialized");
}
/* Create a new kernel thread */
thread_t* sched_create_kernel_thread(void (*func)(void), const char* name) {
    thread_t* thread = NULL;
    for (int i = 2; i < MAX_THREADS; i++) {
        if (threads[i].state == THREAD_STATE_UNUSED) {
            thread = &threads[i];
            break;
        }
    }
    
    if (!thread) { kerror("No free thread slots"); return NULL; }
    
    void* stack = kmalloc(KERNEL_STACK_SIZE);
    if (!stack) { kerror("Failed to allocate kernel stack"); return NULL; }
    
    thread->tid = next_tid++;
    thread->process = current_process;
    thread->state = THREAD_STATE_READY;
    thread->kernel_stack = (uint64_t)stack + KERNEL_STACK_SIZE;
    thread->user_stack = 0;
    thread->rip = (uint64_t)func;
    thread->rflags = 0x202;
    thread->wake_time = 0;
    
    uint64_t* stack_ptr = (uint64_t*)thread->kernel_stack;
    *--stack_ptr = 0; *--stack_ptr = 0; *--stack_ptr = 0; *--stack_ptr = 0;
    *--stack_ptr = 0; *--stack_ptr = 0; *--stack_ptr = 0; *--stack_ptr = 0;
    *--stack_ptr = 0; *--stack_ptr = 0; *--stack_ptr = 0; *--stack_ptr = 0;
    *--stack_ptr = 0; *--stack_ptr = 0;
    *--stack_ptr = thread->rflags; *--stack_ptr = thread->rip;
    thread->rsp = (uint64_t)stack_ptr;
    
    add_to_ready(thread);
    kdebug("Created kernel thread %d: %s", thread->tid, name ? name : "unnamed");
    return thread;
}

/* Create a new user process */
process_t* sched_create_process(const char* name, uint64_t* page_dir) {
    process_t* proc = (process_t*)kmalloc(sizeof(process_t));
    if (!proc) return NULL;
    
    proc->pid = next_pid++;
    proc->ppid = current_process ? current_process->pid : 0;
    strncpy(proc->name, name ? name : "process", sizeof(proc->name) - 1);
    proc->page_directory = page_dir ? page_dir : vmm_create_address_space();
    proc->heap_start = (void*)VMM_USER_START;
    proc->heap_end = (void*)VMM_USER_START;
    proc->next = process_list;
    process_list = proc;
    
    kinfo("Created process %d: %s", proc->pid, proc->name);
    return proc;
}
/* Create a user thread */
thread_t* sched_create_user_thread(process_t* proc, uint64_t entry, uint64_t stack_top) {
    thread_t* thread = NULL;
    for (int i = 2; i < MAX_THREADS; i++) {
        if (threads[i].state == THREAD_STATE_UNUSED) {
            thread = &threads[i];
            break;
        }
    }
    if (!thread) return NULL;
    
    void* kstack = kmalloc(KERNEL_STACK_SIZE);
    if (!kstack) return NULL;
    
    thread->tid = next_tid++;
    thread->process = proc;
    thread->state = THREAD_STATE_READY;
    thread->kernel_stack = (uint64_t)kstack + KERNEL_STACK_SIZE;
    thread->user_stack = stack_top;
    thread->rip = entry;
    thread->rflags = 0x202 | 0x3000;
    thread->wake_time = 0;
    
    uint64_t* stack_ptr = (uint64_t*)thread->kernel_stack;
    *--stack_ptr = 0x23; *--stack_ptr = thread->user_stack;
    *--stack_ptr = thread->rflags; *--stack_ptr = 0x1B; *--stack_ptr = thread->rip;
    for (int i = 0; i < 15; i++) *--stack_ptr = 0;
    thread->rsp = (uint64_t)stack_ptr;
    
    add_to_ready(thread);
    return thread;
}

static void add_to_ready(thread_t* thread) {
    thread->next = ready_list;
    if (ready_list) ready_list->prev = thread;
    ready_list = thread;
}

static void remove_from_ready(thread_t* thread) {
    if (thread->prev) thread->prev->next = thread->next;
    if (thread->next) thread->next->prev = thread->prev;
    if (ready_list == thread) ready_list = thread->next;
    thread->prev = thread->next = NULL;
}

static thread_t* pick_next_thread(void) {
    thread_t* next = ready_list;
    if (next) { remove_from_ready(next); return next; }
    return idle_thread_ptr;
}

extern void context_switch(thread_t* old, thread_t* new);

static void schedule(void) {
    if (!scheduler_started) return;
    cpu_disable_interrupts();
    
    thread_t* prev = current_thread;
    thread_t* next = pick_next_thread();
    if (next == prev) { cpu_enable_interrupts(); return; }
    
    if (prev->state == THREAD_STATE_RUNNING) {
        prev->state = THREAD_STATE_READY;
        add_to_ready(prev);
    }
    next->state = THREAD_STATE_RUNNING;
    
    current_thread = next;
    gdt_set_kernel_stack(next->kernel_stack);
    
    if (prev->process != next->process) {
        current_process = next->process;
        vmm_switch_address_space(next->process->page_directory);
    }
    
    context_switch(prev, next);
    cpu_enable_interrupts();
}

void sched_timer_tick(void) {
    scheduler_ticks++;
    
    thread_t* sleep = sleep_list;
    while (sleep) {
        thread_t* next = sleep->next;
        if (sleep->wake_time <= scheduler_ticks) {
            if (sleep->prev) sleep->prev->next = sleep->next;
            if (sleep->next) sleep->next->prev = sleep->prev;
            if (sleep_list == sleep) sleep_list = sleep->next;
            sleep->prev = sleep->next = NULL;
            sleep->state = THREAD_STATE_READY;
            add_to_ready(sleep);
        }
        sleep = next;
    }
    
    if (current_thread && current_thread != idle_thread_ptr) {
        static int ticks_in_quantum = 0;
        ticks_in_quantum++;
        if (ticks_in_quantum >= TICKS_PER_QUANTUM) {
            ticks_in_quantum = 0;
            schedule();
        }
    }
}

void sched_sleep(uint64_t ms) {
    cpu_disable_interrupts();
    current_thread->state = THREAD_STATE_SLEEPING;
    current_thread->wake_time = scheduler_ticks + (ms * TIMER_FREQ + 999) / 1000;
    
    thread_t** list = &sleep_list;
    while (*list && (*list)->wake_time <= current_thread->wake_time) list = &(*list)->next;
    current_thread->next = *list;
    if (*list) (*list)->prev = current_thread;
    *list = current_thread;
    current_thread->prev = NULL;
    
    schedule();
    cpu_enable_interrupts();
}

void sched_yield(void) { schedule(); }

void sched_exit(int status) {
    cpu_disable_interrupts();
    current_thread->state = THREAD_STATE_ZOMBIE;
    schedule();
    for (;;) cpu_halt();
}

thread_t* sched_get_current_thread(void) { return current_thread; }
process_t* sched_get_current_process(void) { return current_process; }
uint64_t sched_get_ticks(void) { return scheduler_ticks; }