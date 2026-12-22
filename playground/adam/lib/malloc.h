#ifndef MALLOC_H
#define MALLOC_H

#include <stdint.h>

void heap_init(void);
void *malloc(uint64_t size);
void free(void *ptr);
uint64_t heap_used(void);

#endif