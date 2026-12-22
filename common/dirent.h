#ifndef ARCHAOS_DIRENT_H
#define ARCHAOS_DIRENT_H

#include <stdint.h>

#define FS_DIRENT_DIRECTORY 0x0001u
#define FS_DIRENT_NAME_MAX 256

/* Fixed-size syscall ABI record; contains no kernel pointers. */
typedef struct dirent {
    uint16_t flags;
    uint16_t name_length;
    char name[FS_DIRENT_NAME_MAX];
} dirent;

#endif
