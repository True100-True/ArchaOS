#include "syscall_set.h"
#include "handlers.h"
#include "../IPC/stream.h"

/*
This is made to set a simple ABI
This is made to bootstrap for the adam process

ABI:

ID,Name,args
FS SYS
1, write, (path, buffer pointer, size of buffer)
2, read, (path, buffer pointer, size of buffer)
3, list, (path, dirent buffer, record capacity) -> record count
4, create (path, data, size, flags)
5, delete (file/folder, path)
6, console write, (stream, buffer pointer, size)
8, open, (path, flags)
9, close, (descriptor)
10, read, (descriptor, buffer pointer, size)
11, write, (descriptor, buffer pointer, size)
12, lseek, (descriptor, signed offset, whence)

*/

void syscall_set() {
    
    // Filesystem 
    assign_syscall(1, (syscall_fn)write_file_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(2, (syscall_fn)read_file_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(3, (syscall_fn)list_files_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(4, (syscall_fn)create_file_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(5, (syscall_fn)delete_file_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(6, (syscall_fn)console_write_handler, SYSCALL_FLAG_EXISTS);

    assign_syscall(7, (syscall_fn)exec_file, SYSCALL_FLAG_EXISTS);

    // UNIX-style file descriptors and device streams.
    assign_syscall(STREAM_SYS_OPEN, (syscall_fn)stream_open_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(STREAM_SYS_CLOSE, (syscall_fn)stream_close_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(STREAM_SYS_READ, (syscall_fn)stream_read_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(STREAM_SYS_WRITE, (syscall_fn)stream_write_handler, SYSCALL_FLAG_EXISTS);
    assign_syscall(STREAM_SYS_LSEEK, (syscall_fn)stream_seek_handler, SYSCALL_FLAG_EXISTS);

    assign_syscall(13, (syscall_fn)end, SYSCALL_FLAG_EXISTS);
    assign_syscall(14, (syscall_fn)waitpid, SYSCALL_FLAG_EXISTS);



    return;
}
