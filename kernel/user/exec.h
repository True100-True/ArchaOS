#ifndef USER_EXEC_H
#define USER_EXEC_H

#include <stdint.h>

#define MAX_ARGS 16
#define ARG_BYTES 4096


struct exec_args {
    int argc, envc;
    char *argv[MAX_ARGS];
    char *envp[MAX_ARGS];
    uint64_t used;
    char data[ARG_BYTES];
    char path[256];
};

int64_t launch_user_elf(const char *path, const struct exec_args *args);

#endif
