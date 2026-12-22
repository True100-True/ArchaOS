#include "stream.h"

#include "../device/device.h"
#include "../fs/fs.h"
#include "../lib/kmalloc.h"
#include "../lib/stdio.h"
#include "../lib/string.h"
#include "../arch/x86_64/mm/vmm.h"

#define STREAM_FD_COUNT 64
#define STREAM_MAX_TRANSFER (1024u * 1024u)
#define STREAM_PATH_MAX 256

enum stream_kind {
    STREAM_FREE,
    STREAM_FILE,
    STREAM_DEVICE,
    STREAM_CONSOLE_IN,
    STREAM_CONSOLE_OUT
};

typedef struct stream_handle {
    enum stream_kind kind;
    uint64_t access;
    uint64_t offset;
    uint8_t append;
    union {
        char *file_path;
        device *device;
    } target;
} stream_handle;

static stream_handle handles[STREAM_FD_COUNT] = {
    [STREAM_STDIN] = { .kind = STREAM_CONSOLE_IN, .access = STREAM_O_RDONLY },
    [STREAM_STDOUT] = { .kind = STREAM_CONSOLE_OUT, .access = STREAM_O_WRONLY },
    [STREAM_STDERR] = { .kind = STREAM_CONSOLE_OUT, .access = STREAM_O_WRONLY }
};

static stream_handle *get_handle(uint64_t fd)
{
    if (fd >= STREAM_FD_COUNT || handles[fd].kind == STREAM_FREE)
        return NULL;
    return &handles[fd];
}

int64_t stream_open(const char *path, uint64_t flags)
{
    const uint64_t allowed_flags = 3u | STREAM_O_CREAT | STREAM_O_EXCL |
                                   STREAM_O_TRUNC | STREAM_O_APPEND;
    uint64_t access = flags & 3u;
    device *target_device;
    struct file *target_file;
    char *saved_path = NULL;
    stream_handle *handle = NULL;
    enum FS_RETURN status;

    if (path == NULL || (flags & ~allowed_flags) != 0 || access == 3u ||
        ((flags & STREAM_O_EXCL) != 0 && (flags & STREAM_O_CREAT) == 0) ||
        ((flags & STREAM_O_TRUNC) != 0 && access == STREAM_O_RDONLY))
        return -1;

    target_device = device_find(path);
    if (target_device == NULL) {
        status = get_file(path, &target_file);
        if (status == FS_NOT_FOUND && (flags & STREAM_O_CREAT) != 0) {
            if (create_file(path, NULL, 0, 0) != FS_SUCCESS)
                return -1;
            status = get_file(path, &target_file);
        } else if (status == FS_SUCCESS &&
                   (flags & (STREAM_O_CREAT | STREAM_O_EXCL)) ==
                   (STREAM_O_CREAT | STREAM_O_EXCL)) {
            return -1;
        }
        if (status != FS_SUCCESS)
            return -1;

        size_t path_size = strlen(path);
        if (path_size == 0 || path_size >= STREAM_PATH_MAX)
            return -1;
        saved_path = kmalloc(path_size + 1);
        if (saved_path == NULL)
            return -1;
        memcpy(saved_path, path, path_size + 1);

        if ((flags & STREAM_O_TRUNC) != 0) {
            kfree(target_file->data);
            target_file->data = NULL;
            target_file->size = 0;
        }
    } else if ((flags & (STREAM_O_CREAT | STREAM_O_EXCL | STREAM_O_TRUNC)) != 0) {
        return -1;
    }

    for (uint64_t fd = 0; fd < STREAM_FD_COUNT; ++fd) {
        if (handles[fd].kind == STREAM_FREE) {
            handle = &handles[fd];
            break;
        }
    }
    if (handle == NULL) {
        kfree(saved_path);
        return -1;
    }

    memset(handle, 0, sizeof(*handle));
    handle->access = access;
    handle->append = (flags & STREAM_O_APPEND) != 0;
    if (target_device != NULL) {
        handle->kind = STREAM_DEVICE;
        handle->target.device = target_device;
    } else {
        handle->kind = STREAM_FILE;
        handle->target.file_path = saved_path;
    }
    return (int64_t)(handle - handles);
}

int64_t stream_close(uint64_t fd)
{
    stream_handle *handle = get_handle(fd);
    if (handle == NULL)
        return -1;
    if (handle->kind == STREAM_FILE)
        kfree(handle->target.file_path);
    memset(handle, 0, sizeof(*handle));
    return 0;
}

int64_t stream_read(uint64_t fd, void *buffer, size_t size)
{
    stream_handle *handle = get_handle(fd);
    struct file *file;
    uint64_t available;

    if (handle == NULL || handle->access == STREAM_O_WRONLY ||
        (size != 0 && buffer == NULL) || size > INT64_MAX)
        return -1;

    if (handle->kind == STREAM_DEVICE)
        return device_read(handle->target.device, buffer, size);
    if (handle->kind == STREAM_CONSOLE_IN) {
        device *input = device_find("/dev/stdin");
        return input == NULL ? 0 : device_read(input, buffer, size);
    }
    if (handle->kind != STREAM_FILE)
        return -1;

    if (get_file(handle->target.file_path, &file) != FS_SUCCESS)
        return -1;
    if (handle->offset >= file->size || size == 0)
        return 0;
    if (file->data == NULL)
        return -1;

    available = file->size - handle->offset;
    if (size > available)
        size = (size_t)available;
    memcpy(buffer, (const uint8_t *)file->data + handle->offset, size);
    handle->offset += size;
    return (int64_t)size;
}

int64_t stream_write(uint64_t fd, const void *buffer, size_t size)
{
    stream_handle *handle = get_handle(fd);
    struct file *file;
    uint64_t end;

    if (handle == NULL || handle->access == STREAM_O_RDONLY ||
        (size != 0 && buffer == NULL) || size > INT64_MAX)
        return -1;
    if (size == 0)
        return 0;

    if (handle->kind == STREAM_DEVICE)
        return device_write(handle->target.device, buffer, size);
    if (handle->kind == STREAM_CONSOLE_OUT) {
        const uint8_t *bytes = buffer;
        for (size_t i = 0; i < size; ++i)
            putchar((char)bytes[i]);
        return (int64_t)size;
    }
    if (handle->kind != STREAM_FILE)
        return -1;

    if (get_file(handle->target.file_path, &file) != FS_SUCCESS)
        return -1;
    if (file->size != 0 && file->data == NULL)
        return -1;
    if (handle->append)
        handle->offset = file->size;
    if (size > UINT64_MAX - handle->offset)
        return -1;
    end = handle->offset + size;
    if (end > SIZE_MAX)
        return -1;

    if (end > file->size) {
        void *grown = kmalloc((size_t)end);
        if (grown == NULL)
            return -1;
        if (file->size != 0 && file->data != NULL)
            memcpy(grown, file->data, file->size);
        if (end > file->size)
            memset((uint8_t *)grown + file->size, 0, (size_t)(end - file->size));
        kfree(file->data);
        file->data = grown;
        file->size = (size_t)end;
    }

    memcpy((uint8_t *)file->data + handle->offset, buffer, size);
    handle->offset = end;
    return (int64_t)size;
}

int64_t stream_seek(uint64_t fd, int64_t offset, uint64_t whence)
{
    stream_handle *handle = get_handle(fd);
    struct file *file;
    uint64_t base;
    uint64_t next;

    if (handle == NULL || handle->kind != STREAM_FILE ||
        get_file(handle->target.file_path, &file) != FS_SUCCESS)
        return -1;
    if (whence == STREAM_SEEK_SET)
        base = 0;
    else if (whence == STREAM_SEEK_CUR)
        base = handle->offset;
    else if (whence == STREAM_SEEK_END)
        base = file->size;
    else
        return -1;

    if (offset < 0) {
        uint64_t distance = (uint64_t)(-(offset + 1)) + 1;
        if (distance > base)
            return -1;
        next = base - distance;
    } else {
        if (base > (uint64_t)INT64_MAX ||
            (uint64_t)offset > (uint64_t)INT64_MAX - base)
            return -1;
        next = base + (uint64_t)offset;
    }

    if (next > (uint64_t)INT64_MAX)
        return -1;

    handle->offset = next;
    return (int64_t)next;
}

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

static int valid_user_buffer(uint64_t address, uint64_t size)
{
    if (size > STREAM_MAX_TRANSFER)
        return 0;
    if (size == 0)
        return 1;
    return address != 0 && user_range_mapped(address, size);
}

uint64_t stream_open_handler(syscall_arg args)
{
    char path[STREAM_PATH_MAX];
    if (!copy_user_path(path, sizeof(path), args.arg1))
        return (uint64_t)-1;
    return (uint64_t)stream_open(path, args.arg2);
}

uint64_t stream_close_handler(syscall_arg args)
{
    return (uint64_t)stream_close(args.arg1);
}

uint64_t stream_read_handler(syscall_arg args)
{
    if (!valid_user_buffer(args.arg2, args.arg3))
        return (uint64_t)-1;
    return (uint64_t)stream_read(args.arg1, (void *)(uintptr_t)args.arg2,
                                 (size_t)args.arg3);
}

uint64_t stream_write_handler(syscall_arg args)
{
    if (!valid_user_buffer(args.arg2, args.arg3))
        return (uint64_t)-1;
    return (uint64_t)stream_write(args.arg1, (const void *)(uintptr_t)args.arg2,
                                  (size_t)args.arg3);
}

uint64_t stream_seek_handler(syscall_arg args)
{
    return (uint64_t)stream_seek(args.arg1, (int64_t)args.arg2, args.arg3);
}
