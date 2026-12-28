#include "tty.h"

#include "device.h"
#include "../graphics/graphics.h"
#include "../lib/stdio.h"

void tty_put(char c, uint32_t foreground, uint32_t background, font_t font)
{
    term_draw_char(c, foreground, background, font);
}

static int64_t tty_callback(enum device_operation operation,
                            void *buffer, size_t size)
{
    const char *bytes = buffer;

    /* No line input yet: report end of data, as stdin did before. */
    if (operation == DEVICE_READ)
        return 0;

    for (size_t i = 0; i < size; ++i)
        tty_put(bytes[i], STDIO_FOREGROUND, STDIO_BACKGROUND, current_font);
    return (int64_t)size;
}

int tty_init(void)
{
    return create_device("tty0", (uintptr_t)tty_callback);
}
