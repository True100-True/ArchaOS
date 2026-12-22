#ifndef KERNEL_DEVICE_H
#define KERNEL_DEVICE_H

#include <stddef.h>
#include <stdint.h>

enum device_operation {
    DEVICE_READ,
    DEVICE_WRITE
};

/* Return the number of bytes handled, or -1 on failure. */
typedef int64_t (*device_callback)(enum device_operation operation,
                                   void *buffer, size_t size);

typedef struct device {
    char *name;
    const char *file_path;
    device_callback callback;
    struct device *next;
} device;

/* Kernel drivers register a callback; user programs open its /dev path. */
int create_device(char *name, uintptr_t callback);
device *device_find(const char *path);
int64_t device_read(device *target, void *buffer, size_t size);
int64_t device_write(device *target, const void *buffer, size_t size);

#endif
