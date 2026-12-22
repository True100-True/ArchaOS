#include "ps2.h"

#include "device.h"
#include "../arch/x86_64/io.h"

#define PS2_STATUS_PORT 0x64
#define PS2_DATA_PORT   0x60
#define PS2_STATUS_OUTPUT_FULL 0x01
#define PS2_STATUS_AUX_DATA    0x20

/* Return raw scan-code bytes currently waiting at the PS/2 controller. */
static int64_t ps2_input_read(enum device_operation operation,
                              void *buffer, size_t size)
{
    uint8_t *output = buffer;
    size_t read_count = 0;
    size_t polls = 0;
    size_t poll_limit = size > SIZE_MAX - 32 ? SIZE_MAX : size + 32;

    if (operation != DEVICE_READ || (size != 0 && buffer == NULL))
        return -1;

    /* A mouse can share the PS/2 controller; drain and ignore its bytes. */
    while (read_count < size && polls < poll_limit) {
        uint8_t status = inb(PS2_STATUS_PORT);
        ++polls;
        if ((status & PS2_STATUS_OUTPUT_FULL) == 0)
            break;

        uint8_t value = inb(PS2_DATA_PORT);
        if ((status & PS2_STATUS_AUX_DATA) == 0)
            output[read_count++] = value;
    }
    return (int64_t)read_count;
}

int ps2_global_input_init(void)
{
    return create_device("ginput", (uintptr_t)ps2_input_read);
}
