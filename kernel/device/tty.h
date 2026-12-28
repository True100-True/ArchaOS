#ifndef KERNEL_TTY_H
#define KERNEL_TTY_H

#include "../graphics/graphics.h"

/* The one place where console text reaches the screen.
 * Safe to call before kmalloc/fs are initialised. */
void tty_put(char c, uint32_t foreground, uint32_t background, font_t font);

/* Registers /dev/tty0. Needs kmalloc and the filesystem. 0 on success. */
int tty_init(void);

#endif
