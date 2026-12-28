#ifndef KERNEL_STREAM_H
#define KERNEL_STREAM_H

#include <stddef.h>
#include <stdint.h>

#include "../arch/x86_64/syscalls/syscalls.h"

/* Small POSIX-style descriptor ABI. */
#define STREAM_SYS_OPEN  8
#define STREAM_SYS_CLOSE 9
#define STREAM_SYS_READ  10
#define STREAM_SYS_WRITE 11
#define STREAM_SYS_LSEEK 12

#define STREAM_O_RDONLY 0u
#define STREAM_O_WRONLY 1u
#define STREAM_O_RDWR   2u
#define STREAM_O_CREAT  0x40u
#define STREAM_O_EXCL   0x80u
#define STREAM_O_TRUNC  0x200u
#define STREAM_O_APPEND 0x400u

#define STREAM_SEEK_SET 0u
#define STREAM_SEEK_CUR 1u
#define STREAM_SEEK_END 2u

#define STREAM_STDIN  0
#define STREAM_STDOUT 1
#define STREAM_STDERR 2

/* Binds fds 0, 1 and 2 to a registered device. */
int stream_init_std(const char *path);

int64_t stream_open(const char *path, uint64_t flags);
int64_t stream_close(uint64_t fd);
int64_t stream_read(uint64_t fd, void *buffer, size_t size);
int64_t stream_write(uint64_t fd, const void *buffer, size_t size);
int64_t stream_seek(uint64_t fd, int64_t offset, uint64_t whence);

uint64_t stream_open_handler(syscall_arg args);
uint64_t stream_close_handler(syscall_arg args);
uint64_t stream_read_handler(syscall_arg args);
uint64_t stream_write_handler(syscall_arg args);
uint64_t stream_seek_handler(syscall_arg args);

#endif
