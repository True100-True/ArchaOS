#ifndef KERNEL_PS2_H
#define KERNEL_PS2_H

// This is really just a test for device.
// Expect removal soon

/* Register a read-only raw PS/2 keyboard stream at /dev/global_input. */
int ps2_global_input_init(void);

#endif
