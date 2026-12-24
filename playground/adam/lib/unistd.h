#ifndef ADAM_UNISTD_H
#define ADAM_UNISTD_H

#include <stdint.h>
#include "../../../common/dirent.h"
#include <stddef.h>

#define STDIO 0
#define STDOUT 1
#define STDERR 2

#define ADAM_SYS_WRITE_FILE 1
#define ADAM_SYS_READ_FILE 2
#define ADAM_SYS_CONSOLE_WRITE 6
#define ADAM_SYS_OPEN 8
#define ADAM_SYS_CLOSE 9
#define ADAM_SYS_READ 10
#define ADAM_SYS_WRITE 11
#define ADAM_SYS_FD_WRITE ADAM_SYS_WRITE
#define ADAM_SYS_LIST_FILE 3
#define ADAM_SYS_CREATE_FILE 4
#define ADAM_FS_DIRECTORY 1u
#define ADAM_SYS_LSEEK 12

#define ADAM_O_RDONLY 0u
#define ADAM_O_WRONLY 1u
#define ADAM_O_RDWR   2u
#define ADAM_O_CREAT  0x40u
#define ADAM_O_EXCL   0x80u
#define ADAM_O_TRUNC  0x200u
#define ADAM_O_APPEND 0x400u

#define ADAM_SEEK_SET 0u
#define ADAM_SEEK_CUR 1u
#define ADAM_SEEK_END 2u

#define ADAM_SYS_EXEC 7

typedef struct syscall_arg {
    uint64_t arg1;
    uint64_t arg2;
    uint64_t arg3;
    uint64_t arg4;
    uint64_t arg5;
    uint64_t arg6;
} syscall_arg;

static inline int64_t adam_syscall6(uint64_t id, syscall_arg arg) {
    register uint64_t r10 __asm__("r10") = arg.arg4;
    register uint64_t r8  __asm__("r8")  = arg.arg5;
    register uint64_t r9  __asm__("r9")  = arg.arg6;
    uint64_t result = id;

    __asm__ volatile (
        "syscall"
        : "+a"(result)
        : "D"(arg.arg1),
          "S"(arg.arg2),
          "d"(arg.arg3),
          "r"(r10),
          "r"(r8),
          "r"(r9)
        : "rcx", "r11", "memory"
    );

    return (int64_t)result;
}


static uint64_t strlen(const char *buffer) {
    uint64_t length = 0;
    while (buffer[length] != '\0')
        ++length;
    return length;
}

static inline void tst_print(const char* buffer) {
    uint64_t result = ADAM_SYS_WRITE;
    register uint64_t arg0 __asm__("rdi") = 1;
    register uint64_t arg1 __asm__("rsi") = (uint64_t)(uintptr_t)buffer;
    register uint64_t arg2 __asm__("rdx") = strlen(buffer);

    __asm__ volatile(
        "syscall"
        : "+a"(result)
        : "r"(arg0), "r"(arg1), "r"(arg2)
        : "rcx", "r11", "memory"
    );
}

static inline int64_t read_file(const char* path, char* buf, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = (uint64_t)buf,
        .arg3 = (uint64_t)size
    };
    return adam_syscall6(ADAM_SYS_READ_FILE, sys);
}

static inline int64_t write_file(const char* path, char* buf, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = (uint64_t)buf,
        .arg3 = (uint64_t)size
    };
    return adam_syscall6(ADAM_SYS_WRITE_FILE, sys);
}

static inline int64_t create_file(const char* path, const void* data,
                                  uint64_t size, uint64_t flags) {
    syscall_arg sys = {
        .arg1 = (uint64_t)(uintptr_t)path,
        .arg2 = (uint64_t)(uintptr_t)data,
        .arg3 = size,
        .arg4 = flags
    };
    return adam_syscall6(ADAM_SYS_CREATE_FILE, sys);
}

static inline int64_t list_files(const char* path, dirent *entries,
                                 uint64_t capacity) {
    syscall_arg sys = {
        .arg1 = (uint64_t)(uintptr_t)path,
        .arg2 = (uint64_t)(uintptr_t)entries,
        .arg3 = capacity
    };
    return adam_syscall6(ADAM_SYS_LIST_FILE, sys);
}

static inline int64_t adam_open(const char *path, uint64_t flags) {
    syscall_arg sys = {
        .arg1 = (uint64_t)(uintptr_t)path,
        .arg2 = flags
    };
    return adam_syscall6(ADAM_SYS_OPEN, sys);
}

static inline int64_t adam_close(int fd) {
    syscall_arg sys = { .arg1 = (uint64_t)fd };
    return adam_syscall6(ADAM_SYS_CLOSE, sys);
}

static inline int64_t adam_read(int fd, void *buffer, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)fd,
        .arg2 = (uint64_t)(uintptr_t)buffer,
        .arg3 = size
    };
    return adam_syscall6(ADAM_SYS_READ, sys);
}

static inline int64_t adam_write(int fd, const void *buffer, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)fd,
        .arg2 = (uint64_t)(uintptr_t)buffer,
        .arg3 = size
    };
    return adam_syscall6(ADAM_SYS_WRITE, sys);
}

static inline int64_t adam_fd_write(int fd, const void *buffer, uint64_t size) {
    return adam_write(fd, buffer, size);
}

static inline int64_t adam_lseek(int fd, int64_t offset, uint64_t whence) {
    syscall_arg sys = {
        .arg1 = (uint64_t)fd,
        .arg2 = (uint64_t)offset,
        .arg3 = whence
    };
    return adam_syscall6(ADAM_SYS_LSEEK, sys);
}

static inline int64_t adam_exec(const char* path) {
    const char *argv[] = { path, NULL };
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = 1,
        .arg3 = (uint64_t)argv,
        .arg4 = 0
    };
    return adam_syscall6(ADAM_SYS_EXEC, sys);
}

static inline int64_t adam_execve(const char* path, int argc, const char* argv[], const char* envp[]) {
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = (uint64_t)argc,
        .arg3 = (uint64_t)argv,
        .arg4 = (uint64_t)envp
    };
    return adam_syscall6(ADAM_SYS_EXEC, sys);
}


#endif
