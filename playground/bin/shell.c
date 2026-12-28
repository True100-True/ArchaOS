// Minimal interactive shell for the raw PS/2 input device.

#include "lib/unistd.h"
#include "lib/stdio.h"

#include <stdbool.h>
#include <stdint.h>

#define INPUT_CAPACITY 128
#define EXEC_PATH_CAPACITY 160
#define SHELL_MAX_ARGS 16 

static const char keymap[128] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4',
    [0x06] = '5', [0x07] = '6', [0x08] = '7', [0x09] = '8',
    [0x0a] = '9', [0x0b] = '0', [0x0c] = '-', [0x0d] = '=',
    [0x0f] = '\t',
    [0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r',
    [0x14] = 't', [0x15] = 'y', [0x16] = 'u', [0x17] = 'i',
    [0x18] = 'o', [0x19] = 'p', [0x1a] = '[', [0x1b] = ']',
    [0x1e] = 'a', [0x1f] = 's', [0x20] = 'd', [0x21] = 'f',
    [0x22] = 'g', [0x23] = 'h', [0x24] = 'j', [0x25] = 'k',
    [0x26] = 'l', [0x27] = ';', [0x28] = '\'', [0x29] = '`',
    [0x2b] = '\\',
    [0x2c] = 'z', [0x2d] = 'x', [0x2e] = 'c', [0x2f] = 'v',
    [0x30] = 'b', [0x31] = 'n', [0x32] = 'm', [0x33] = ',',
    [0x34] = '.', [0x35] = '/', [0x39] = ' '
};

static const char shifted_keymap[128] = {
    [0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$',
    [0x06] = '%', [0x07] = '^', [0x08] = '&', [0x09] = '*',
    [0x0a] = '(', [0x0b] = ')', [0x0c] = '_', [0x0d] = '+',
    [0x1a] = '{', [0x1b] = '}', [0x27] = ':', [0x28] = '"',
    [0x29] = '~', [0x2b] = '|', [0x33] = '<', [0x34] = '>',
    [0x35] = '?'
};

static bool string_equal(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static bool has_elf_suffix(const char *text)
{
    uint64_t length = 0;
    while (text[length] != '\0')
        ++length;
    return length >= 4 && text[length - 4] == '.' &&
           text[length - 3] == 'e' && text[length - 2] == 'l' &&
           text[length - 1] == 'f';
}

static bool append_text(char *destination, uint64_t capacity,
                        uint64_t *length, const char *text)
{
    while (*text != '\0') {
        if (*length + 1 >= capacity)
            return false;
        destination[(*length)++] = *text++;
    }
    destination[*length] = '\0';
    return true;
}

static void execute_command(char *command)
{
    const char *argv[SHELL_MAX_ARGS + 1];
    int argc = 0;
    char *read = command;
    char *write = command;

    while (*read != '\0') {
        while (*read == ' ' || *read == '\t')
            ++read;

        if (*read == '\0')
            break;

        if (argc == SHELL_MAX_ARGS) {
            print("Too many arguments.\n");
            return;
        }

        argv[argc++] = write;

        char quote = '\0';

        while (*read != '\0') {
            char c = *read++;

            if (quote != '\0') {
                if (c == quote) {
                    quote = '\0';          /* closing quote */
                } else if (c == '\\' && quote == '"' && *read != '\0') {
                    *write++ = *read++;     /* escape inside double quotes */
                } else {
                    *write++ = c;
                }
            } else {
                if (c == '\'' || c == '"') {
                    quote = c;             /* opening quote */
                } else if (c == '\\' && *read != '\0') {
                    *write++ = *read++;     /* escaped character */
                } else if (c == ' ' || c == '\t') {
                    break;                  /* end of argument */
                } else {
                    *write++ = c;
                }
            }
        }

        if (quote != '\0') {
            print("Unclosed quote.\n");
            return;
        }

        *write++ = '\0';
    }

    argv[argc] = NULL;


    if (argc == 0)
        return;

    char path[EXEC_PATH_CAPACITY];
    uint64_t length = 0;
    const char *name = argv[0];
    bool ok;

    if (*name == '/') {
        ok = append_text(path, sizeof(path), &length, name);
    } else {
        ok = append_text(path, sizeof(path), &length, "/binit/") &&
             append_text(path, sizeof(path), &length, name) &&
             (has_elf_suffix(name) ||
              append_text(path, sizeof(path), &length, ".elf"));
    }

    if (!ok) {
        print("Command path is too long.\n");
        return;
    }

    int pid = _execve(path, argc, argv, NULL);
    print("[&] = %d \n", pid);
    if (pid < 0) {
        print("Could not execute %s\n", path);
    }
    _waitpid(pid);
}

int main(void)
{
    int input_fd = (int)_open("/dev/ginput", _O_RDONLY);
    if (input_fd < 0) {
        print("Failed to open /dev/ginput.\n");
        return 1;
    }

    char line[INPUT_CAPACITY];
    uint64_t length = 0;
    bool left_shift = false;
    bool right_shift = false;
    bool caps_lock = false;
    bool extended_code = false;

    print("\n\nArchaOS shell Version 0.0\nMIT licenes\nCopyright (c) TheDev\n> ");
    for (;;) {
        uint8_t scan_code;
        int64_t bytes_read = _read(input_fd, &scan_code, sizeof(scan_code));
        if (bytes_read < 0) {
            print("Input read failed.\n");
            (void)_close(input_fd);
            return 1;
        }
        if (bytes_read == 0)
            continue;

        if (scan_code == 0xe0 || scan_code == 0xe1) {
            extended_code = true;
            continue;
        }
        if (extended_code) {
            extended_code = false;
            continue;
        }

        if ((scan_code & 0x80) != 0) {
            uint8_t released = scan_code & 0x7f;
            if (released == 0x2a)
                left_shift = false;
            else if (released == 0x36)
                right_shift = false;
            continue;
        }

        if (scan_code == 0x2a) {
            left_shift = true;
            continue;
        }
        if (scan_code == 0x36) {
            right_shift = true;
            continue;
        }
        if (scan_code == 0x3a) {
            caps_lock = !caps_lock;
            continue;
        }
        if (scan_code == 0x1c) {
            line[length] = '\0';
            print("\n");
            execute_command(line);
            length = 0;
            print("> ");
            continue;
        }
        if (scan_code == 0x0e) {
            if (length != 0) {
                --length;
                line[length] = '\0';
                print("\b");
            }
            continue;
        }

        char character = keymap[scan_code];
        if (character >= 'a' && character <= 'z') {
            if (caps_lock != (left_shift || right_shift))
                character = (char)(character - 'a' + 'A');
        } else if (left_shift || right_shift) {
            if (shifted_keymap[scan_code] != '\0')
                character = shifted_keymap[scan_code];
        }

        if (character != '\0' && character != '\t' &&
            length < sizeof(line) - 1) {
            line[length++] = character;
            char echo[2] = {character, '\0'};
            print(echo);
        }
    }
}
