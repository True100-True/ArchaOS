#ifndef PANIC_H
#define PANIC_H

#include "../lib/stdio.h"
#include "../lib/string.h"
#include <stdint.h>
#include "../config.h"
#include "../graphics/graphics.h"


void panic_ready(uint64_t sh, uint64_t sw);
void kernel_panic(const char* msg, int err_code);

#endif