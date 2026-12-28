#ifndef KERNEL_TTY_H
#define KERNEL_TTY_H

/* The one place where console text reaches the screen.
 * Safe to call before kmalloc/fs are initialised. */
void tty_putc(char c);

/* Registers /dev/tty0. Needs kmalloc and the filesystem. 0 on success. */
int tty_init(void);

#endif
