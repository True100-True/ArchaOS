#include "sheduler.h"

#include "../lib/kmalloc.h"

#define SCHEDULER_MAX_TASKS 256
#define NO_CURRENT_SLOT UINT64_MAX
#define INTERRUPT_FLAG (1u << 9)

extern void set_tss_rsp0(uint64_t rsp0);

/* PID is the next unique task ID to assign. */
uint64_t PID = 0;

static process_t *processes[SCHEDULER_MAX_TASKS];
static thread_t *tasks[SCHEDULER_MAX_TASKS];
static uint64_t task_ids[SCHEDULER_MAX_TASKS];
static uint64_t current_slot = NO_CURRENT_SLOT; // currently running
static context_t *idle_context = NULL;
static int tasks_lock = 0;

uint64_t current_kernel_rsp;

static uint64_t save_and_disable_interrupts(void)
{
    uint64_t flags;
    __asm__ volatile("pushfq; popq %0; cli" : "=r"(flags) :: "memory");
    return flags;
}

static void restore_interrupts(uint64_t flags)
{
    if (flags & INTERRUPT_FLAG)
        __asm__ volatile("sti" ::: "memory");
}

static void lock_tasks(void)
{
    while (__atomic_test_and_set(&tasks_lock, __ATOMIC_ACQUIRE))
        __asm__ volatile("pause");
}

static void unlock_tasks(void)
{
    __atomic_clear(&tasks_lock, __ATOMIC_RELEASE);
}

uint64_t scheduler_current_pid(void)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();

    uint64_t pid = UINT64_MAX;   /* no task running */
    if (current_slot != NO_CURRENT_SLOT && tasks[current_slot] != NULL)
        pid = task_ids[current_slot];

    unlock_tasks();
    restore_interrupts(flags);
    return pid;
}

static void destroy_task(uint64_t pid)
{
    thread_t *task = tasks[pid];
    if (task == NULL)
        return;

    /* cpu_state points into kernel_stack, so free only the stack allocation. */
    kfree(task->kernel_stack);
    task->kernel_stack = NULL;
    task->cpu_state = NULL;
    kfree(task);
    tasks[pid] = NULL;
    if (processes[pid] != NULL) {
        vdestroy_addr_space(processes[pid]->space);
        kfree(processes[pid]);
        processes[pid] = NULL;
    }
}

static uint64_t find_task_slot(uint64_t pid)
{
    for (uint64_t slot = 0; slot < SCHEDULER_MAX_TASKS; ++slot) {
        if (tasks[slot] != NULL && task_ids[slot] == pid)
            return slot;
    }
    return SCHEDULER_MAX_TASKS;
}

static uint64_t find_proc_slot(uint64_t pid)
{
    for (uint64_t slot = 0; slot < SCHEDULER_MAX_TASKS; ++slot) {
        if (processes[slot] != NULL && task_ids[slot] == pid)
            return slot;
    }
    return SCHEDULER_MAX_TASKS;
}

static void reap_dead_tasks(uint64_t running_slot)
{
    for (uint64_t slot = 0; slot < SCHEDULER_MAX_TASKS; ++slot) {
        thread_t *task = tasks[slot];
        if (task != NULL && task->thread_status == DEAD && slot != running_slot)
            destroy_task(slot);
    }
}

void refresh_scheduler(void)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();
    reap_dead_tasks(current_slot);
    unlock_tasks();
    restore_interrupts(flags);
}

SCHEDULER_RETURN create_user_task(
    uint64_t entry,
    uint64_t user_stack,
    address_space_t *space, uint64_t* pid)
{
    if (entry == 0 || user_stack == 0 || space == NULL)
        return SCHED_INVALID_ARGUMENT;

    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();

    if (PID == UINT64_MAX) {
        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_FULL;
    }

    uint64_t slot;
    for (slot = 0; slot < SCHEDULER_MAX_TASKS; ++slot) {
        if (tasks[slot] == NULL)
            break;
    }

    if (slot == SCHEDULER_MAX_TASKS) {
        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_FULL;
    }

    thread_t created = thread_create_user(entry, user_stack);

    if (created.kernel_stack == NULL || created.cpu_state == NULL) {
        if (created.kernel_stack != NULL)
            kfree(created.kernel_stack);

        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_NO_MEMORY;
    }

    thread_t *task = kmalloc(sizeof(*task));

    if (task == NULL) {
        kfree(created.kernel_stack);

        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_NO_MEMORY;
    }

    process_t *proc = kmalloc(sizeof(*proc));

    if (proc == NULL) {
        kfree(created.kernel_stack);
        kfree(task);

        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_NO_MEMORY;
    }

    // Initialize thread and process.
    *task = created;

    proc->pid = PID;
    proc->thread = task;
    proc->space = space;

    // Register task and process in the same slot.
    processes[slot] = proc;
    tasks[slot] = task;
    task_ids[slot] = PID;
    *pid = PID;

    ++PID;

    unlock_tasks();
    restore_interrupts(flags);

    return SCHED_SUCCESS;
}

SCHEDULER_RETURN kill_task(uint64_t pid)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();

    uint64_t slot = find_task_slot(pid);
    thread_t *task = slot == SCHEDULER_MAX_TASKS ? NULL : tasks[slot];
    if (task == NULL || task->thread_status == DEAD) {
        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_NOT_FOUND;
    }

    uint64_t proc_slot = find_proc_slot(pid);
    process_t *proc = slot == SCHEDULER_MAX_TASKS ? NULL : processes[proc_slot];
    if (proc == NULL) {
        unlock_tasks();
        restore_interrupts(flags);
        return SCHED_NOT_FOUND;
    }

    vdestroy_addr_space(proc->space);
    kfree(proc);

    thread_kill(task);
    if (slot != current_slot)
        destroy_task(slot);
    kfree(task);

    unlock_tasks();
    restore_interrupts(flags);
    return SCHED_SUCCESS;
}

void scheduler_task_exit(void)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();

    if (current_slot != NO_CURRENT_SLOT && tasks[current_slot] != NULL)
        thread_kill(tasks[current_slot]);

    unlock_tasks();
    restore_interrupts(flags);

    /* The next timer tick switches away and reaps this task's stack later. */
    for (;;)
        __asm__ volatile("sti; hlt" ::: "memory");
}

int scheduler_task_alive(uint64_t pid)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();

    uint64_t slot = find_task_slot(pid);
    int alive = slot != SCHEDULER_MAX_TASKS &&
                tasks[slot]->thread_status != DEAD;

    unlock_tasks();
    restore_interrupts(flags);
    return alive;
}

thread_t *cur_task(uint64_t pid)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();
    uint64_t slot = find_task_slot(pid);
    thread_t *task = slot == SCHEDULER_MAX_TASKS ? NULL : tasks[slot];
    unlock_tasks();
    restore_interrupts(flags);
    return task;
}

context_t *scheduler_tick(context_t *interrupted_context)
{
    uint64_t flags = save_and_disable_interrupts();
    lock_tasks();

    uint64_t interrupted_slot = current_slot;
    if (interrupted_slot == NO_CURRENT_SLOT ||
        tasks[interrupted_slot] == NULL) {
        idle_context = interrupted_context;
        current_slot = NO_CURRENT_SLOT;
        interrupted_slot = NO_CURRENT_SLOT;
    } else {
        thread_t *interrupted_task = tasks[interrupted_slot];
        interrupted_task->cpu_state = interrupted_context;
        if (interrupted_task->thread_status == RUNNING)
            interrupted_task->thread_status = READY;
    }

    /* A task that was interrupted on its own stack can only be freed later. */
    reap_dead_tasks(interrupted_slot);

    uint64_t start = interrupted_slot == NO_CURRENT_SLOT
        ? 0
        : (interrupted_slot + 1) % SCHEDULER_MAX_TASKS;
    thread_t *next = NULL;

    for (uint64_t offset = 0; offset < SCHEDULER_MAX_TASKS; ++offset) {
        uint64_t pid = (start + offset) % SCHEDULER_MAX_TASKS;
        thread_t *candidate = tasks[pid];
        if (candidate != NULL &&
            (candidate->thread_status == READY ||
             candidate->thread_status == RUNNING)) {
            next = candidate;
            current_slot = pid;
            break;
        }
    }

    if (next == NULL) {
        current_slot = NO_CURRENT_SLOT;
        vswitch_addr_space(&kernel_addr_space);
        unlock_tasks();
        restore_interrupts(flags);
        return idle_context != NULL ? idle_context : interrupted_context;
    }
    next->thread_status = RUNNING;

    context_t *next_context = next->cpu_state;

    if (next_context == NULL) {
        // This task is corrupted; don't switch to it.
        current_slot = NO_CURRENT_SLOT;
        vswitch_addr_space(&kernel_addr_space);
        next->thread_status = DEAD;
        unlock_tasks();
        restore_interrupts(flags);
        return interrupted_context;
    }

    uint64_t kernel_stack_top =
        (uint64_t)(uintptr_t)next->kernel_stack + STACK_SIZE;

    set_tss_rsp0(kernel_stack_top);
    syscall_set_kernel_stack(kernel_stack_top);

    unlock_tasks();
    restore_interrupts(flags);

    process_t *proc = processes[current_slot];

    if (proc == NULL || proc->space == NULL) {
        next->thread_status = DEAD;
        current_slot = NO_CURRENT_SLOT;
        unlock_tasks();
        restore_interrupts(flags);
        return interrupted_context;
    }

    vswitch_addr_space(proc->space);


    /// colonoscopy
    return next_context;
    return next_context != NULL ? next_context : interrupted_context;
}
#include "../user/handlers.h"

uint64_t waitpid(syscall_arg args) {
    while (scheduler_task_alive(args.arg1))
        __asm__ volatile("sti; hlt; cli" ::: "memory");
    return 0;
}

// syscall wrapper 
uint64_t end() {
    scheduler_task_exit();   /* never returns */
    return 0;
}