#ifndef THREAD_H
#define THREAD_H

#include <stdint.h>

// Credit: https://baponkar.github.io/Osdev-Notes/05_Scheduling/02_Scheduler.html

typedef struct {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rbp;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;

    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
} context_t;

typedef enum {
    READY,
    RUNNING,
    DEAD,
    ASLEEP
} status_t;

typedef struct thread_t {
    status_t thread_status;
    uint8_t *kernel_stack; // Treated as a general stack
    context_t *cpu_state; // Saved register frame on the thread's kernel stack
    
    struct thread_t* next; // Form chain
} thread_t;

// ASM functions

extern context_t *grab_context();
extern void restore_context(context_t *ctx);

thread_t thread_create_kernel(uint64_t entry);
thread_t thread_create_user(uint64_t entry, uint64_t user_stack);

void thread_kill(thread_t *thread);
void thread_switch(thread_t *current_thread, thread_t *switch_to);

context_t *catch_current_context(context_t *context);

#endif // THREAD_H
