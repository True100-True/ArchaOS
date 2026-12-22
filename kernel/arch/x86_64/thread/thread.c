#include "thread.h"

#include "../../../lib/string.h"
#include "../../../lib/kmalloc.h"
#include "../mm/vmm.h"
#include "../cpu/gdt/gdt.h"

extern void scheduler_task_exit(void) __attribute__((noreturn));

__attribute__((naked, noreturn)) static void thread_return_trampoline(void) {
    __asm__ volatile(
        "call scheduler_task_exit\n"
        "1: sti\n"
        "hlt\n"
        "jmp 1b\n"
    );
}

static context_t *initial_user_context(uint8_t *kernel_stack, uint64_t stack_size,
        uint64_t entry, uint64_t user_stack ) {
    uint64_t top = (uint64_t)(uintptr_t)kernel_stack + stack_size;
    top &= ~0xFULL;
    context_t *ctx = (context_t *)(uintptr_t)(
        top - sizeof(context_t) - 2 * sizeof(uint64_t)
    );

    *ctx = (context_t){0};

    ctx->rip = entry;
    ctx->cs = USER_CS | 3;
    ctx->rflags = 0x202;

    uint64_t *privilege_frame = (uint64_t *)(ctx + 1);

    //user_stack &= ~0xFULL;
    //user_stack -= 8;

    privilege_frame[0] = user_stack;
    privilege_frame[1] = USER_DS | 3;

    return ctx;
}

context_t *initial_context(uint8_t *kernel_stack, uint64_t stack_size, uint64_t entry_point) {
    uint64_t stack_top = (uint64_t)kernel_stack + stack_size;
    stack_top &= ~0xFULL;
    uint64_t *return_address = (uint64_t *)(stack_top - sizeof(uint64_t));
    *return_address = (uint64_t)(uintptr_t)thread_return_trampoline;
    context_t *ctx = (context_t *)((uint8_t *)return_address - sizeof(context_t));

    *ctx = (context_t){0};

    ctx->rip = entry_point;
    ctx->cs = get_cs();
    ctx->rflags = 0x202;

    return ctx;
}

context_t *catch_current_context(context_t *context) {
    return context;
}

// MAIN callables

thread_t thread_create_kernel(uint64_t entry) {
    thread_t task = {0};

    task.kernel_stack = kmalloc(STACK_SIZE);
    if (!task.kernel_stack)
        return task;

    task.cpu_state = initial_context(
        task.kernel_stack,
        STACK_SIZE,
        entry
    );

    if (!task.cpu_state) {
        kfree(task.kernel_stack);
        return (thread_t){0};
    }

    task.thread_status = READY;
    return task;
}

thread_t thread_create_user(uint64_t entry, uint64_t user_stack) {
    thread_t task = {0};

    task.kernel_stack = kmalloc(STACK_SIZE);
    if (!task.kernel_stack)
        return task;

    task.cpu_state = initial_user_context(
        task.kernel_stack,
        STACK_SIZE,
        entry,
        user_stack
    );


    if (!task.cpu_state) {
        kfree(task.kernel_stack);
        return (thread_t){0};
    }

    task.thread_status = READY;
    return task;
}

void thread_kill(thread_t *thread) {
    thread->thread_status = DEAD;
    // Mark it dead and scheduler will clean it up
}

// Scheduler helper 
void thread_switch(thread_t *current_thread, thread_t *next) {
    // Get current context and store it
    context_t *current_context = grab_context();
    current_thread->cpu_state = current_context;

    // Get context from switch_to and restore it
    context_t* next_context = next->cpu_state;
    restore_context(next_context);
}
