#include "stdio.h"

void print(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vaprint(format, args);
    va_end(args);
}

void vaprint(const char *format, va_list args) {
    while(*format) {
        if (*format != '%') {
            Putchar(*format, STDIO_FOREGROUND, STDIO_BACKGROUND); // default background and foreground
            format++;
            continue;
        }

        format++;

        if (!*format)
            break;

        switch (*format) {
            case 'd': {
                int value = va_arg(args, int);
                print_int(value);
                break;
            } case 'u': {
                unsigned int value = va_arg(args, unsigned int);
                print_uint(value);
                break;
            } case 'n': { 
                uint64_t value = va_arg(args, uint64_t);
                print_u64(value);
                break;
            } case 's': {
                const char *value = va_arg(args, const char *);
                print_char(value); 
                break;
            } case 'x': {
                int value = va_arg(args, int);
                print_hex(value);
                break;
            } case 'l': {
                if (format[1] == 'x') {
                    uint64_t value = va_arg(args, uint64_t);
                    print_u64_hex(value);
                    format += 2;
                } else {
                    Putchar('%', STDIO_FOREGROUND, STDIO_BACKGROUND);
                    Putchar('l', STDIO_FOREGROUND, STDIO_BACKGROUND);
                    format++;
                }
                break;
            } case '%': break;
            default:
                Putchar('%', STDIO_FOREGROUND, STDIO_BACKGROUND);
                Putchar(*format, STDIO_FOREGROUND, STDIO_BACKGROUND);
                format += 2;
                continue; // idk how this behaves in switch (skips while OR switch)
        }
        format++;
    }
    va_end(args);
}