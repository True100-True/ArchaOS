#include "lib/unistd.h"
#include "lib/malloc.h"
#include "lib/stdio.h"
#include "../../common/version.h"

#include <stdint.h>

#ifndef NULL
#define NULL (void*)0
#endif

enum FS_RETURN {
    FS_SUCCESS       = (1u << 0),
    FS_FAIL          = (1u << 1),
    FS_NOT_FOUND     = (1u << 2),
    FS_INVALID_PATH  = (1u << 3),
    FS_NOT_A_DIR     = (1u << 4),
    FS_IS_A_DIR      = (1u << 5),
    FS_BUF_TOO_SMALL = (1u << 6),
    FS_INVALID_FILE  = (1u << 7), 
    FS_FILE_TOO_SMALL = (1u << 8),
    FS_PERMISSION_DENIED = (1u << 9),
    FS_DIR_NOT_EMPTY = (1u << 10),
    FS_INVALID_FS    = (1u << 11),
    FS_ALR_EXIST     = (1u << 12),
    FS_INV_ARG       = (1u << 13),
    FS_INV_PATH      = (1u << 14),
};

const char *fs_error_string(enum FS_RETURN error) {
    switch (error) {
        case FS_SUCCESS:           return "Success";
        case FS_FAIL:              return "General filesystem failure";
        case FS_NOT_FOUND:         return "File or directory not found";
        case FS_INVALID_PATH:      return "Invalid path";
        case FS_NOT_A_DIR:         return "Not a directory";
        case FS_IS_A_DIR:          return "Is a directory";
        case FS_BUF_TOO_SMALL:     return "Buffer too small";
        case FS_INVALID_FILE:      return "Invalid file";
        case FS_FILE_TOO_SMALL:    return "File too small";
        case FS_PERMISSION_DENIED: return "Permission denied";
        case FS_DIR_NOT_EMPTY:     return "Directory not empty";
        case FS_INVALID_FS:        return "Invalid filesystem";
        case FS_ALR_EXIST:         return "File or directory already exists";
        case FS_INV_ARG:           return "Invalid argument";
        case FS_INV_PATH:          return "Invalid path";
        default:                   return "Unknown filesystem error";
    }
}

static void print_scan_code(uint8_t code) {
    static const char digits[] = "0123456789ABCDEF";
    char line[] = "scan: 0x00\n";
    line[8] = digits[code >> 4];
    line[9] = digits[code & 0x0F];
    adam_write(STDOUT, line, 11);
}

static void sys_add(const char *path, const char *text, uint64_t flags) {
    int64_t ret = create_file(path, text, text ? strlen(text) : 0, flags);
    if (ret != FS_SUCCESS && ret != FS_ALR_EXIST)
        print("sysfs: cannot create %s\n", path);
}

static void init_sys(void) {
    sys_add("/sys", 0, ADAM_FS_DIRECTORY);
    sys_add("/sys/kernel", 0, ADAM_FS_DIRECTORY);
    
    sys_add("/sys/kernel/name", "ArchaOS\n", 0);
    sys_add("/sys/kernel/version", ARCHAOS_KERNEL_VERSION "\n", 0);
    sys_add("/sys/kernel/playground", ARCHAOS_PLAYGOUND_VERSION "\n", 0);
    sys_add("/sys/kernel/arch", "x86_64\n", 0);

    sys_add("/sys/proc/", 0, ADAM_FS_DIRECTORY);
}

// We gonna land here !!! (MAIN ENTRY POINT)
void let_there_be_light() {
    print("ArchaOS ");
    print(ARCHAOS_PLAYGOUND_VERSION);
    heap_init();
    init_sys();

    // list devices
    dirent devices[16];
    int64_t device_count = list_files("/dev", devices, 16);
    if (device_count < 0) {
        print("Failed to list in directory...\n");
    } else {
        print("List of devices: \n");
        for (int64_t i = 0; i < device_count; ++i) {
            if (devices[i].flags & FS_DIRENT_DIRECTORY)
                print("\tFolder: ");
            else
                print("\tFile: ");
            print(devices[i].name);
            print("\n");
        }
    }

    

    uint64_t size = 20;
    char *hack = NULL;
    int ret;
    for (;;) {
        hack = malloc(size + 1);
        if (hack == NULL) {
            ret = FS_FAIL;
            break;
        }
        for (uint64_t i = 0; i <= size; ++i)
            hack[i] = '\0';

        ret = read_file("/test.txt", hack, size);
        print("RET: ");
        print(fs_error_string((enum FS_RETURN)ret));
        print("\n");

        if (ret != FS_BUF_TOO_SMALL)
            break;
        free(hack);
        hack = NULL;
        size += 20;
    }
    if (ret == FS_SUCCESS) {
        print("\nTest: %s \n", hack);
    }
    free(hack);

    int exec = adam_exec("/binit/shell.elf");
    if (exec == -1) {
        print("Failed to execute primary shell\n");
    }
    print("PID: %d \n", exec);
}
