#ifndef _UNISTD_H
#define _UNISTD_H

#include <stdint.h>
#include "../../../common/dirent.h"
#include <stddef.h>

#define STDIO 0
#define STDOUT 1
#define STDERR 2

#define _SYS_WRITE_FILE 1
#define _SYS_READ_FILE 2
#define _SYS_CONSOLE_WRITE 6
#define _SYS_OPEN 8
#define _SYS_CLOSE 9
#define _SYS_READ 10
#define _SYS_WRITE 11
#define _SYS_FD_WRITE _SYS_WRITE
#define _SYS_LIST_FILE 3
#define _SYS_LSEEK 12

#define _O_RDONLY 0u
#define _O_WRONLY 1u
#define _O_RDWR   2u
#define _O_CREAT  0x40u
#define _O_EXCL   0x80u
#define _O_TRUNC  0x200u
#define _O_APPEND 0x400u

#define _SEEK_SET 0u
#define _SEEK_CUR 1u
#define _SEEK_END 2u

#define _SYS_EXEC 7

typedef struct syscall_arg {
    uint64_t arg1;
    uint64_t arg2;
    uint64_t arg3;
    uint64_t arg4;
    uint64_t arg5;
    uint64_t arg6;
} syscall_arg;

static inline int64_t _syscall6(uint64_t id, syscall_arg arg) {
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
    uint64_t result = _SYS_WRITE;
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
    return _syscall6(_SYS_READ_FILE, sys);
}

static inline int64_t write_file(const char* path, char* buf, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = (uint64_t)buf,
        .arg3 = (uint64_t)size
    };
    return _syscall6(_SYS_WRITE_FILE, sys);
}

static inline int64_t _list_files(const char* path, dirent *entries,
                                 uint64_t capacity) {
    syscall_arg sys = {
        .arg1 = (uint64_t)(uintptr_t)path,
        .arg2 = (uint64_t)(uintptr_t)entries,
        .arg3 = capacity
    };
    return _syscall6(_SYS_LIST_FILE, sys);
}

static inline int64_t _open(const char *path, uint64_t flags) {
    syscall_arg sys = {
        .arg1 = (uint64_t)(uintptr_t)path,
        .arg2 = flags
    };
    return _syscall6(_SYS_OPEN, sys);
}

static inline int64_t _close(int fd) {
    syscall_arg sys = { .arg1 = (uint64_t)fd };
    return _syscall6(_SYS_CLOSE, sys);
}

static inline int64_t _read(int fd, void *buffer, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)fd,
        .arg2 = (uint64_t)(uintptr_t)buffer,
        .arg3 = size
    };
    return _syscall6(_SYS_READ, sys);
}

static inline int64_t _write(int fd, const void *buffer, uint64_t size) {
    syscall_arg sys = {
        .arg1 = (uint64_t)fd,
        .arg2 = (uint64_t)(uintptr_t)buffer,
        .arg3 = size
    };
    return _syscall6(_SYS_WRITE, sys);
}

static inline int64_t _fd_write(int fd, const void *buffer, uint64_t size) {
    return _write(fd, buffer, size);
}

static inline int64_t _lseek(int fd, int64_t offset, uint64_t whence) {
    syscall_arg sys = {
        .arg1 = (uint64_t)fd,
        .arg2 = (uint64_t)offset,
        .arg3 = whence
    };
    return _syscall6(_SYS_LSEEK, sys);
}

static inline int64_t _exec(const char* path) {
    const char *argv[] = { path, NULL };
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = 1,
        .arg3 = (uint64_t)argv,
        .arg4 = 0
    };
    return _syscall6(_SYS_EXEC, sys);
}

static inline int64_t _execve(const char* path, int argc, const char* argv[], const char* envp[]) {
    syscall_arg sys = {
        .arg1 = (uint64_t)path,
        .arg2 = (uint64_t)argc,
        .arg3 = (uint64_t)argv,
        .arg4 = (uint64_t)envp
    };
    return _syscall6(_SYS_EXEC, sys);
}

static inline int64_t _waitpid(uint64_t pid) {
    syscall_arg sys = {
        .arg1 = pid
    };
    return _syscall6(14, sys);
}


#endif
