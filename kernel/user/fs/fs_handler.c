#include "../../fs/fs.h" // For the fs itself
#include "../../arch/x86_64/mm/vmm.h"
#include "../../../common/dirent.h"

#include "../../lib/stdio.h"

#define LIST_PATH_MAX 256
#define LIST_MAX_ENTRIES 256

static int copy_user_path(char *destination, size_t capacity, uint64_t source)
{
    if (source == 0 || destination == NULL || capacity == 0)
        return 0;

    for (size_t i = 0; i < capacity; ++i) {
        uint64_t address = source + i;
        if (address < source || !user_range_mapped(address, 1))
            return 0;
        destination[i] = *(const char *)(uintptr_t)address;
        if (destination[i] == '\0')
            return 1;
    }
    return 0;
}

// Syscall handler/wrappers for FS

uint64_t write_file_handler(syscall_arg args) {
    enum FS_RETURN a = write_file_content(
        (const char*)args.arg1, 
        (void*)args.arg2, 
        (size_t)args.arg3
    );
    return (uint64_t)a;
}

uint64_t read_file_handler(syscall_arg args) {
    enum FS_RETURN a = read_file_content(
        (const char*)args.arg1, 
        (void*)args.arg2, 
        (size_t)args.arg3
    );
    return (uint64_t)a;
}

uint64_t list_files_handler(syscall_arg args) {
    char path[LIST_PATH_MAX];
    struct file *files = NULL;
    uint64_t count = 0;

    /* ABI: path, dirent buffer, buffer capacity in records. */
    if (!copy_user_path(path, sizeof(path), args.arg1) ||
        args.arg3 > LIST_MAX_ENTRIES)
        return (uint64_t)-1;

    if (list_files(path, &files) != FS_SUCCESS)
        return (uint64_t)-1;

    for (struct file *file = files; file != NULL; file = file->next) {
        if (count >= args.arg3 || strlen(file->name) >= FS_DIRENT_NAME_MAX)
            return (uint64_t)-1;
        ++count;
    }
    if (count == 0)
        return 0;

    uint64_t bytes = count * sizeof(dirent);
    if (args.arg2 == 0 || !user_range_mapped(args.arg2, bytes))
        return (uint64_t)-1;

    dirent *output = (dirent *)(uintptr_t)args.arg2;
    uint64_t index = 0;
    for (struct file *file = files; file != NULL; file = file->next) {
        size_t name_length = strlen(file->name);
        dirent entry = {0};
        entry.flags = (file->flags & FS_IS_DIRECTORY) ? FS_DIRENT_DIRECTORY : 0;
        entry.name_length = (uint16_t)name_length;
        memcpy(entry.name, file->name, name_length + 1);
        output[index++] = entry;
    }
    return count;
}

/* ABI: path, data, size, flags (FS_IS_DIRECTORY for a folder). */
uint64_t create_file_handler(syscall_arg args) {
    char path[LIST_PATH_MAX];
    if (!copy_user_path(path, sizeof(path), args.arg1) ||
        (args.arg4 & ~(uint64_t)FS_IS_DIRECTORY) != 0 ||
        (args.arg3 != 0 && !user_range_mapped(args.arg2, args.arg3)))
        return (uint64_t)FS_INV_ARG;
    return (uint64_t)create_file(path, (const void*)(uintptr_t)args.arg2,
                                 (size_t)args.arg3, (enum FS_FLAGS)args.arg4);
}

uint64_t delete_file_handler(syscall_arg args) {
    enum FS_RETURN a = delete_file((const char*)args.arg1);
    return (uint64_t)a;
}

uint64_t console_write_handler(syscall_arg args) {
    const char *buffer = (const char *)(uintptr_t)args.arg2;
    uint64_t size = args.arg3;

    if ((args.arg1 != 1 && args.arg1 != 2) ||
        (size != 0 && (buffer == NULL || !user_range_mapped((uint64_t)(uintptr_t)buffer, size))))
        return SYSCALL_ERROR;
    
    print(buffer);

    return size;
}
