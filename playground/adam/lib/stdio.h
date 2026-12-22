#ifndef STDIO_H 
#define STDIO_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include "unistd.h"

#ifndef NULL 
#define NULL (void*)0 
#endif

#define STDIO_BACKGROUND 0x00102030
#define STDIO_FOREGROUND 0xffffffff

static const char hex_chars[] =
    "0123456789ABCDEF";

// TODO: fix the color thingy
static void Putchar(char c, uint64_t foreground, uint64_t background) {
    adam_write(1, &c, 1);
}

static void print_uint(unsigned int value) {
    if (value >= 10)
        print_uint(value / 10);

    Putchar('0' + (value % 10), STDIO_FOREGROUND, STDIO_BACKGROUND);
}
static void print_int(int value) {
    if (value < 0) {
        Putchar('-', STDIO_FOREGROUND, STDIO_BACKGROUND);
        unsigned int n = 0u - (unsigned int)value;
        print_uint(n);
    } else {
        print_uint((unsigned int)value);
    }
}
static void print_hex(unsigned int value) {
    Putchar('0', STDIO_FOREGROUND, STDIO_BACKGROUND);
    Putchar('x', STDIO_FOREGROUND, STDIO_BACKGROUND);
    for (int i = 7; i >= 0; i--) {
        Putchar(
            hex_chars[(value >> (i * 4)) & 0xF],
            STDIO_FOREGROUND, STDIO_BACKGROUND);
    }
}
static void print_char(const char* to_print ) {
    while (*to_print) {
        Putchar(*to_print, STDIO_FOREGROUND, STDIO_BACKGROUND);
        to_print++;
    }
}
static void print_u64(uint64_t value) { 
    char buf[20]; 
    int i = 0; 
    if (value == 0) { 
        Putchar('0', STDIO_FOREGROUND, STDIO_BACKGROUND); 
        return; 
    } 
    while (value) { 
        buf[i++] = '0' + (value % 10); 
        value /= 10; 
    } 
    while (i--) 
    Putchar(buf[i], STDIO_FOREGROUND, STDIO_BACKGROUND); 
}
static void print_u64_hex(uint64_t value) {
    Putchar('0', STDIO_FOREGROUND, STDIO_BACKGROUND);
    Putchar('x', STDIO_FOREGROUND, STDIO_BACKGROUND);
    for (int i = 15; i >= 0; i--) {
        Putchar(
            hex_chars[(value >> (i * 4)) & 0xF],
            STDIO_FOREGROUND, STDIO_BACKGROUND
        );
    }
}

void vaprint(const char *format, va_list args);
void print(const char *format, ...);

#endif 
