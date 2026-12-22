
#include "exec.h"

#include <stdint.h>
#include "../lib/kmalloc.h"

#include "../fs/fs.h"
#include "../kcode/arch.h"
#include "../scheduler/elf.h"
#include "../scheduler/sheduler.h" // dont mind this
#include "handlers.h"

#define ELF_PT_LOAD 1
#define ELF_ET_EXEC 2
#define ELF_EM_X86_64 62
#define USER_IMAGE_MIN 0x0000008000000000ULL
#define USER_ADDRESS_LIMIT 0x0000800000000000ULL
#define USER_STACK_TOP 0x00007FFFFFFFF000ULL
#define USER_STACK_PAGES 16
#define USER_STACK_STRIDE ((USER_STACK_PAGES + 1) * PAGE_SIZE)
#define MAX_USER_IMAGE_SIZE (64ULL * 1024 * 1024)

extern void enter_user_mode(uint64_t entry, uint64_t stack) __attribute__((noreturn));

static uint64_t next_user_stack_slot;

static uint64_t page_floor(uint64_t address)
{
    return address & ~(PAGE_SIZE - 1);
}

static uint64_t page_ceil(uint64_t address)
{
    return (address + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
}


/*
 * These two helpers use the existing VMM functions.
 * map_user_page() and user_range_mapped() operate on the active CR3,
 * so temporarily switch to the target address space.
 */

static int map_user_page_in_space(uint64_t phys, uint64_t virt, uint64_t pml4_phys)
{
    return map_user_page(phys, virt, pml4_phys);
}

static uint64_t irq_save(void)
{
    uint64_t flags;
    __asm__ volatile("pushfq; popq %0; cli" : "=r"(flags) :: "memory");
    return flags;
}

static void irq_restore(uint64_t flags)
{
    if (flags & (1u << 9))
        __asm__ volatile("sti" ::: "memory");
}

static int user_range_mapped_in_space(uint64_t virt, uint64_t size, uint64_t pml4_phys)
{
    uint64_t flags = irq_save();
    uint64_t old_cr3 = read_cr3();

    write_cr3(pml4_phys);
    int result = user_range_mapped(virt, size);
    write_cr3(old_cr3);

    irq_restore(flags);
    return result;
}

static void unmap_user_range(uint64_t start, uint64_t end, uint64_t pml4_phys)
{
    for (uint64_t page = start; page < end; page += PAGE_SIZE) {
        uint64_t phys = unmap_page(page, pml4_phys);

        if (phys != 0)
            pfree(phys);
    }
}


static int allocate_user_stack(uint64_t image_start, uint64_t image_end,
                               uint64_t pml4_phys,
                               uint64_t *stack_start, uint64_t *stack_top)
{
    const uint64_t max_slots = (USER_STACK_TOP - USER_IMAGE_MIN) / USER_STACK_STRIDE;

    for (;;) {
        uint64_t slot = __atomic_fetch_add(&next_user_stack_slot, 1,
                                           __ATOMIC_RELAXED);
        if (slot >= max_slots)
            return 0;

        uint64_t top = USER_STACK_TOP - slot * USER_STACK_STRIDE;
        uint64_t start = top - USER_STACK_PAGES * PAGE_SIZE;

        /* An executable may itself be linked high in the user address space. */
        if (image_start < top && start < image_end)
            continue;

        /* Also avoid pages already used by another loaded image or stack. */
        int range_available = 1;
        for (uint64_t page = start; page < top; page += PAGE_SIZE) {
            if (user_range_mapped_in_space(page, PAGE_SIZE, pml4_phys)) {
                range_available = 0;
                break;
            }
        }
        if (!range_available)
            continue;

        *stack_start = start;
        *stack_top = top;
        return 1;
    }
}

static int map_zeroed_user_range(uint64_t start, uint64_t end, uint64_t *mapped_end, uint64_t pml4_phys)
{

    *mapped_end = start;
    for (uint64_t page = start; page < end; page += PAGE_SIZE) {
        uint64_t phys = palloc();
        if (phys == 0) {
            print("ELF: physical page allocation failed\n");
            return 0;
        }
        
        if (map_user_page_in_space(phys, page, pml4_phys) != 0) {
            print("ELF: virtual page already mapped at %lx\n", page);
            pfree(phys);
            return 0;
        }
        
        /*
        * Do not memset the user virtual address here.
        * The kernel CR3 is active again.
        *
        * Use the physical mapping available to the kernel instead.
        */
        memset((void *)(uintptr_t)(phys + PASSTHRU_BASE), 0, PAGE_SIZE);

        *mapped_end = page + PAGE_SIZE;
    }
    return 1;
}

static int user_ok(uint64_t addr, uint64_t size)
{
    return addr >= USER_IMAGE_MIN && addr < USER_ADDRESS_LIMIT &&
           size <= USER_ADDRESS_LIMIT - addr && user_range_mapped(addr, size);
}

static int copy_string(char *dst, size_t max, const char *src)
{
    for (size_t i = 0; i < max; ++i) {
        if (!user_ok((uint64_t)src + i, 1))
            return 0;
        dst[i] = src[i];
        if (dst[i] == '\0')
            return 1;
    }
    return 0; /* too long */
}

static int copy_arg(struct exec_args *a, const char *src, char **out)
{
    char *dst = a->data + a->used;
    if (!copy_string(dst, ARG_BYTES - a->used, src))
        return 0;
    while (a->data[a->used++] != '\0')
        ;
    *out = dst;
    return 1;
}

/* The new address space must be active and interrupts disabled. */
static uint64_t push_args(uint64_t sp, const struct exec_args *a)
{
    uint64_t strings = sp - a->used;
    memcpy((void *)strings, a->data, a->used);

    /* argc, argv, NULL, envp, NULL */
    sp = strings - (a->argc + a->envc + 3) * sizeof(uint64_t);
    sp &= ~15ULL;

    uint64_t *out = (uint64_t *)sp;
    *out++ = a->argc;
    for (int i = 0; i < a->argc; ++i)
        *out++ = strings + (a->argv[i] - a->data);
    *out++ = 0;
    for (int i = 0; i < a->envc; ++i)
        *out++ = strings + (a->envp[i] - a->data);
    *out = 0;

    return sp;
}

int64_t launch_user_elf(const char *path, const struct exec_args *args) {
    struct file *file = NULL;
    enum FS_RETURN file_status = get_file(path, &file);
    if (file_status != FS_SUCCESS || file == NULL || file->data == NULL ||
        file->size < sizeof(Elf64_Ehdr)) {
        print("ELF: file lookup failed (%u)\n", (uint64_t)file_status);
        return 0;
    }

    const uint8_t *image = (const uint8_t *)file->data;
    const Elf64_Ehdr *header = (const Elf64_Ehdr *)image;

    if (header->e_ident[0] != 0x7f || header->e_ident[1] != 'E' ||
        header->e_ident[2] != 'L' || header->e_ident[3] != 'F' ||
        header->e_ident[4] != 2 || header->e_ident[5] != 1 ||
        header->e_type != ELF_ET_EXEC || header->e_machine != ELF_EM_X86_64 ||
        header->e_version != 1 || header->e_ehsize != sizeof(Elf64_Ehdr) ||
        header->e_phentsize != sizeof(Elf64_Phdr) || header->e_phnum == 0 ||
        header->e_phoff > file->size ||
        header->e_phnum > (file->size - header->e_phoff) / sizeof(Elf64_Phdr)) {
        print("ELF: invalid ELF header\n");
        return 0;
    }

    const Elf64_Phdr *program_headers = get_program_headers((void *)image);
    uint64_t image_start = UINT64_MAX;
    uint64_t image_end = 0;
    int entry_executable = 0;

    /* Validate everything before allocating anything. */
    for (uint64_t i = 0; i < header->e_phnum; ++i) {
        const Elf64_Phdr *segment = &program_headers[i];
        if (segment->p_type != ELF_PT_LOAD || segment->p_memsz == 0)
            continue;

        if (segment->p_filesz > segment->p_memsz ||
            segment->p_offset > file->size ||
            segment->p_filesz > file->size - segment->p_offset ||
            segment->p_vaddr < USER_IMAGE_MIN ||
            segment->p_vaddr >= USER_ADDRESS_LIMIT ||
            segment->p_memsz > USER_ADDRESS_LIMIT - segment->p_vaddr) {
            print("ELF: invalid load segment\n");
            return 0;
        }

        uint64_t segment_end = segment->p_vaddr + segment->p_memsz;

        if (page_floor(segment->p_vaddr) < image_start)
            image_start = page_floor(segment->p_vaddr);
        if (page_ceil(segment_end) > image_end)
            image_end = page_ceil(segment_end);

        if ((segment->p_flags & 1) != 0 && header->e_entry >= segment->p_vaddr &&
            header->e_entry < segment_end)
            entry_executable = 1;
    }

    if (!entry_executable || image_end - image_start > MAX_USER_IMAGE_SIZE) {
        print("ELF: no executable load segment or image too large\n");
        return 0;
    }

    address_space_t *space = vcreate_addr_space();
    if (space == NULL) {
        print("ELF: cannot create address space\n");
        return 0;
    }

    uint64_t image_mapped_end = image_start;
    uint64_t stack_start = 0;
    uint64_t stack_top = 0;
    uint64_t stack_mapped_end = 0;

    if (!map_zeroed_user_range(image_start, image_end, &image_mapped_end,
                               space->pml4_phys)) {
        print("ELF: cannot map image at %lx\n", image_mapped_end);
        goto fail;
    }

    /* No task switches while another CR3 is temporarily active. */
    uint64_t flags = irq_save();
    uint64_t old_cr3 = read_cr3();
    write_cr3(space->pml4_phys);

    for (uint64_t i = 0; i < header->e_phnum; ++i) {
        const Elf64_Phdr *segment = &program_headers[i];
        if (segment->p_type == ELF_PT_LOAD && segment->p_filesz != 0)
            memcpy((void *)(uintptr_t)segment->p_vaddr,
                   image + segment->p_offset,
                   segment->p_filesz);
    }

    write_cr3(old_cr3);
    irq_restore(flags);

    if (!allocate_user_stack(image_start, image_end, space->pml4_phys,
                             &stack_start, &stack_top)) {
        print("ELF: no user stack range available\n");
        goto fail;
    }

    stack_mapped_end = stack_start;
    if (!map_zeroed_user_range(stack_start, stack_top, &stack_mapped_end,
                               space->pml4_phys)) {
        print("ELF: cannot map user stack at %lx\n", stack_mapped_end);
        goto fail;
    }

    flags = irq_save();
    old_cr3 = read_cr3();
    write_cr3(space->pml4_phys);
    uint64_t user_sp = push_args(stack_top, args);
    write_cr3(old_cr3);
    irq_restore(flags);

    uint64_t pid;
    if (create_user_task(header->e_entry, user_sp, space, &pid) != SCHED_SUCCESS) {
        print("ELF: cannot create task\n");
        goto fail;
    }

    return (int64_t)pid;
fail:
    unmap_user_range(stack_start, stack_mapped_end, space->pml4_phys);
    unmap_user_range(image_start, image_mapped_end, space->pml4_phys);
    vdestroy_addr_space(space);
    return -1;
}


// syscall wrapper
uint64_t exec_file(syscall_arg args)
{
    const char *const *argv = (const char *const *)args.arg3;
    const char *const *envp = (const char *const *)args.arg4;
    int argc = (int)args.arg2;
    uint64_t result = (uint64_t)-1;

    if (argc < 0 || argc > MAX_ARGS)
        return result;

    struct exec_args *a = kmalloc(sizeof(*a));
    if (a == NULL)
        return result;
    a->argc = argc;
    a->envc = 0;
    a->used = 0;

    if (!copy_string(a->path, sizeof(a->path), (const char *)args.arg1))
        goto done;

    for (int i = 0; i < argc; ++i) {
        if (!user_ok((uint64_t)&argv[i], 8) || !copy_arg(a, argv[i], &a->argv[i]))
            goto done;
    }

    while (envp != NULL) {
        if (!user_ok((uint64_t)&envp[a->envc], 8))
            goto done;
        if (envp[a->envc] == NULL)
            break;
        if (a->envc == MAX_ARGS ||
            !copy_arg(a, envp[a->envc], &a->envp[a->envc]))
            goto done;
        a->envc++;
    }

    result = (uint64_t)launch_user_elf(a->path, (const struct exec_args*)a);
done:
    kfree(a);
    return result;
}
