#ifndef MALLOC_H
#define MALLOC_H

#include <stdint.h>
#define HEAP_SIZE (64 * 1024)

void heap_init(void);
void *malloc(uint64_t size);
void free(void *ptr);
uint64_t heap_used(void);

#endif