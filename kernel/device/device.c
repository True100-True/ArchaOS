#include "device.h"

#include "../fs/fs.h"
#include "../lib/kmalloc.h"

static device *devices;

static int valid_device_name(const char *name)
{
    if (name == NULL)
        return 0;

    if (strncmp(name, "/dev/", 5) == 0)
        name += 5;
    else if (name[0] == '/')
        return 0;

    if (name[0] == '\0' || strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
        return 0;

    for (const char *p = name; *p != '\0'; ++p) {
        if (*p == '/')
            return 0;
    }
    return 1;
}

int create_device(char *name, uintptr_t callback)
{
    const char *base;
    size_t name_size;
    char *path;
    struct file *dev_dir;
    enum FS_RETURN status;
    device *entry;
    device_callback handler;

    if (!valid_device_name(name) || callback == 0)
        return -1;

    base = strncmp(name, "/dev/", 5) == 0 ? name + 5 : name;
    name_size = strlen(base);
    path = kmalloc(name_size + 6);
    entry = kmalloc(sizeof(*entry));
    if (path == NULL || entry == NULL) {
        kfree(path);
        kfree(entry);
        return -1;
    }
    memset(entry, 0, sizeof(*entry));

    memcpy(path, "/dev/", 5);
    memcpy(path + 5, base, name_size + 1);
    if (device_find(path) != NULL) {
        kfree(path);
        kfree(entry);
        return -1;
    }

    status = get_file("/dev", &dev_dir);
    if (status == FS_NOT_FOUND) {
        status = create_folder("/dev");
        if (status != FS_SUCCESS) {
            kfree(path);
            kfree(entry);
            return -1;
        }
    } else if (status != FS_IS_A_DIR) {
        kfree(path);
        kfree(entry);
        return -1;
    }

    status = create_file(path, NULL, 0, 0);
    if (status != FS_SUCCESS) {
        kfree(path);
        kfree(entry);
        return -1;
    }

    handler = (device_callback)callback;
    entry->name = path + 5;
    entry->file_path = path;
    entry->callback = handler;
    entry->next = devices;
    devices = entry;
    return 0;
}

device *device_find(const char *path)
{
    if (path == NULL)
        return NULL;

    for (device *entry = devices; entry != NULL; entry = entry->next) {
        if (strcmp(path, entry->file_path) == 0 ||
            strcmp(path, entry->name) == 0)
            return entry;
    }
    return NULL;
}

static int64_t call_device(device *target, enum device_operation operation,
                           void *buffer, size_t size)
{
    int64_t result;

    if (target == NULL || target->callback == NULL ||
        (size != 0 && buffer == NULL))
        return -1;

    result = target->callback(operation, buffer, size);
    if (result < 0 || (uint64_t)result > size)
        return -1;
    return result;
}

int64_t device_read(device *target, void *buffer, size_t size)
{
    return call_device(target, DEVICE_READ, buffer, size);
}

int64_t device_write(device *target, const void *buffer, size_t size)
{
    return call_device(target, DEVICE_WRITE, (void *)buffer, size);
}
