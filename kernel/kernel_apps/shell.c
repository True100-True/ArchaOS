#include "shell.h"

#include <stdint.h>

#include "../lib/kmalloc.h"
#include "../IPC/stream.h"

void start_demo_shell() {
    while (1) {
        char* prompt = kmalloc(200);
    }
}