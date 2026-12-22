#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>
#include "../kcode/arch.h"

typedef enum SCHEDULER_RETURN {
    SCHED_SUCCESS,
    SCHED_NOT_FOUND,
    SCHED_NO_MEMORY,
    SCHED_FULL,
    SCHED_INVALID_ARGUMENT
} SCHEDULER_RETURN;

typedef struct {
    uint64_t pid;
    thread_t* thread;
    address_space_t* space;
} process_t;

/* Next unique task ID; a successful create_task uses its previous value. */
extern uint64_t PID;

SCHEDULER_RETURN create_user_task(uint64_t entry, uint64_t user_stack, address_space_t *space, uint64_t *pid);
SCHEDULER_RETURN kill_task(uint64_t pid);

void scheduler_task_exit(void) __attribute__((noreturn));
thread_t *cur_task(uint64_t pid);
void refresh_scheduler(void);
context_t *scheduler_tick(context_t *interrupted_context);

#endif
