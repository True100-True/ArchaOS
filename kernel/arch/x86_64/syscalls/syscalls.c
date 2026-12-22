#include "syscalls.h"

#include <stdint.h> // For uint64_t, integer types
#include "../../../lib/string.h" // NULL
#include "../cpu/msr/msr.h" // For wrmsr and rdmsr
#include "../../../lib/stdbool.h" // for return type of bool
#include "../cpu/gdt/gdt.h" // For get_cs and get_ds
#include "../cpu/tss/tss.h"


// This basicly controls everything not only applications do stuff but aswell as
// kernel configuration, kernel runtime configuration, scheduler stuff
// is begin set and modified by syscalls, SO its extremly important do have them

// Intel and AMD has same MSR's for syscall
#define MSR_EFER  0xC0000080
#define MSR_STAR  0xC0000081
#define MSR_LSTAR 0xC0000082
#define MSR_FMASK 0xC0000084
#define MSR_GS_BASE 0xC0000101
#define MSR_KERNEL_GS_BASE 0xC0000102

#define SYSCALL_STACK_SIZE (16 * 1024)

typedef struct syscall_cpu_state {
    uint64_t kernel_rsp;
    uint64_t user_rsp;
} syscall_cpu_state_t;

static syscall_handler syscalls[SYSCALL_COUNT] = { 0 };
static syscall_cpu_state_t syscall_cpu_state;
static uint8_t syscall_stack[SYSCALL_STACK_SIZE] __attribute__((aligned(16)));

//// Basic syscalls (write protected, NOT removable OR configurable)


void _init_syscalls(void) {
    /*
    //enable syscalls
    uint64_t efer = rdmsr(MSR_EFER);
    wrmsr(MSR_EFER, efer | (1ULL << 0));   // EFER.SCE

    // Set up entry
    wrmsr(MSR_LSTAR, (uint64_t)syscall_entry);

    // other init
    uint64_t star =
        ((uint64_t)KERNEL_CS << 32) |
        ((uint64_t)(USER_CS - 16) << 48);
    wrmsr(MSR_STAR, star);

    /*
     * Clear IF, TF, and DF on syscall entry.
     * IF = bit 9, TF = bit 8, DF = bit 10.
     *//*
    wrmsr(MSR_FMASK, (1ULL << 9) | (1ULL << 8) | (1ULL << 10));

    */

    // Enable IA32_EFER.SCE.
    wrmsr(MSR_EFER, rdmsr(MSR_EFER) | 1);
    uint64_t star = ((uint64_t)KERNEL_CS << 32) |
                    ((uint64_t)(USER_CS - 16) << 48);
    wrmsr(MSR_STAR, star);
    wrmsr(MSR_LSTAR, (uint64_t)&syscall_entry);
    wrmsr(MSR_FMASK, (1ULL << 9) | (1ULL << 8) | (1ULL << 10));

    syscall_cpu_state.kernel_rsp =
        ((uint64_t)(uintptr_t)syscall_stack + sizeof(syscall_stack)) & ~0xFULL;
    syscall_cpu_state.user_rsp = 0;
    set_tss_rsp0(syscall_cpu_state.kernel_rsp);
    wrmsr(MSR_GS_BASE, 0);
    wrmsr(MSR_KERNEL_GS_BASE, (uint64_t)(uintptr_t)&syscall_cpu_state);
}

// TODO: Proper FLAGS check !!!

enum syscall_return assign_syscall_handler(syscall_handler handler) {
    if (handler.ID >= SYSCALL_COUNT || handler.function == 0) {
        return SYSCALL_INVALID;
    } else if (syscalls[handler.ID].FLAGS & SYSCALL_FLAG_EXISTS) {
        return SYSCALL_TAKEN;
    }
    // Follows the syscall_handler structure
    syscalls[handler.ID] = handler;
    return SYSCALL_SUCCESS;
}
enum syscall_return remove_syscall_handler(syscall_handler handler) {
    if (handler.ID >= SYSCALL_COUNT) {
        return SYSCALL_INVALID;
    }
    syscalls[handler.ID].FLAGS = 0; // 0 -> None existent / unassigned
    return SYSCALL_SUCCESS;
}

enum syscall_return assign_syscall(uint64_t id, syscall_fn function, uint64_t FLAGS) {
    if (id >= SYSCALL_COUNT || function == 0) {
        return SYSCALL_INVALID;
    } else if (syscalls[id].FLAGS & SYSCALL_FLAG_EXISTS) {
        return SYSCALL_TAKEN;
    }
    
    // Follows the syscall_handler structure
    syscalls[id].ID = id;
    syscalls[id].function = function;
    syscalls[id].FLAGS = FLAGS;

    return SYSCALL_SUCCESS;
}
enum syscall_return remove_syscall(uint64_t id) {
    if (id >= SYSCALL_COUNT) {
        return SYSCALL_INVALID;
    }
    syscalls[id].FLAGS = 0; // 0 -> None existent / unassigned
    return SYSCALL_SUCCESS;
}
// TODO: Make a syscall remove and assign with privilagues flags included

//// SYSCALL functions burned by default

// assign syscall wrapper
enum syscall_return assign_syscall_usermode(syscall_arg args) {
    // ARG1 -> desired syscall_handler ID (pointer!!)
    // rest is ignored
    syscall_handler *sys_handler = (syscall_handler *)(uintptr_t)args.arg1;
    return assign_syscall(sys_handler->ID, sys_handler->function, sys_handler->FLAGS);
}

// remove syscall wrapper
enum syscall_return remove_syscall_usermode(syscall_arg args) {
    // ARG1 -> desired syscall_handler ID (pointer!!)
    // rest is ignored
    syscall_handler *sys_handler = (syscall_handler *)(uintptr_t)args.arg1;
    return remove_syscall(sys_handler->ID);
}

// get information about X function
syscall_handler return_syscall_usermode(syscall_arg args) {
    // ARG1 -> desired SYSCALLs ID
    // If syscall ID is too big, return the 2047 ID :)
    // rest is ignored
    uint64_t syscall_id = args.arg1;
    if (syscall_id >= SYSCALL_COUNT)
        return syscalls[2048-1];
    return syscalls[syscall_id];
}


// TODO: properly check return statuses
void syscall_config_mode(syscall_arg args) {
    // Should not be configurable
    // When triggering syscall config mode, 3 services will appear
    // service 1. assign syscall (ID: 2046)
    // service 2. remove syscall (ID: 2047)
    // service 3. get syscall    (ID: 2048)
    // These services are forced into the syscall table
    // meaning if you have syscalls on this ID's already, back them up
    // service 3 returns every information about syscall, FLAGS, syscall_handler and the function pointer
    // No arguments

    //enum syscall_return status;
    
    // remove all existing syscalls occuping that space
    remove_syscall(2046);
    remove_syscall(2047);
    remove_syscall(2048);
    // should be empty either way, but to be sure

    // Means: Assign syscall on ID 2046, function assign_syscall_usermode with flags: exists, only kernel can modify
    unsigned int flags = SYSCALL_FLAG_EXISTS | SYSCALL_FLAG_KERNEL_ONLY;
    assign_syscall(2046, (syscall_fn)assign_syscall_usermode, flags); // TODO: remove hardcoded values
    assign_syscall(2047, (syscall_fn)remove_syscall_usermode, flags);
    assign_syscall(2048, (syscall_fn)return_syscall_usermode, flags);
    return; // perfecto
}
// Parsing syscalls

struct syscall_frame {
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
};

uint64_t syscall_dispatch(struct syscall_frame *f) {
    if (f == NULL || f->rax >= SYSCALL_COUNT ||
        !(syscalls[f->rax].FLAGS & SYSCALL_FLAG_EXISTS) ||
        syscalls[f->rax].function == NULL) {
        return SYSCALL_INVALID; // Work on return types and stuff
    }
    syscall_arg args = {f->rdi, f->rsi, f->rdx, f->r10, f->r8, f->r9};
    return syscalls[f->rax].function(args);
}

void syscall_set_kernel_stack(uint64_t rsp) {
    syscall_cpu_state.kernel_rsp = rsp;
}

// SYSCALL initialize

bool init_syscalls() {
    if (!has_cpu_msr())
        return false;
    
    // Check if CPUID is supported? why
    /*
    uint32_t max_ext = 0;
    __get_cpuid(0x8000000, &max_ext, NULL, NULL, NULL); 
    if (max_ext < 0x8000004) {
        ;
    }*/

    // We don't check for cpu right now, TODO
    _init_syscalls();
    
    // Clear syscalls buffer
    memset(syscalls, 0, sizeof(syscalls));

    // assign configuration syscall
    // ID 2049 is reserved for configuration mode
    assign_syscall(2049, (syscall_fn)syscall_config_mode, 
        SYSCALL_FLAG_EXISTS | SYSCALL_FLAG_WRITE_PROTECTED);
    return true;
}

// TODO: add reserved ID's (now they are only in documentation only)
