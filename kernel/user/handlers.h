#ifndef HANDLERS_H
#define HANDLERS_H

#include <stdint.h>
#include "../kcode/arch.h" // For syscall stuff

// FS stuff
uint64_t write_file_handler(syscall_arg args);
uint64_t read_file_handler(syscall_arg args);
uint64_t list_files_handler(syscall_arg args);
uint64_t create_file_handler(syscall_arg args);
uint64_t delete_file_handler(syscall_arg args);
uint64_t console_write_handler(syscall_arg args);

uint64_t exec_file(syscall_arg args);
uint64_t end();
uint64_t waitpid(syscall_arg args);

#endif
