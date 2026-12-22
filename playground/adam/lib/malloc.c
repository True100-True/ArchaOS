
#include "malloc.h"
#include <stdint.h>
#include <stddef.h>

#define HEAP_SIZE (64 * 1024)
#define ALIGNMENT 16

typedef struct block {
    uint64_t size;
    struct block *next;
    int free;
} block_t;

static uint8_t heap[HEAP_SIZE] __attribute__((aligned(16)));
static block_t *head = NULL;

static uint64_t align_size(uint64_t size) {
    return (size + ALIGNMENT - 1) & ~(uint64_t)(ALIGNMENT - 1);
}

void heap_init(void) {
    head = (block_t *)heap;

    head->size = HEAP_SIZE - sizeof(block_t);
    head->next = NULL;
    head->free = 1;
}

void *malloc(uint64_t size) {
    if (size == 0 || size > HEAP_SIZE - sizeof(block_t))
        return NULL;

    size = align_size(size);

    block_t *current = head;

    while (current) {
        if (current->free && current->size >= size) {

            // Split block if enough space remains
            if (current->size >= size + sizeof(block_t) + ALIGNMENT) {
                block_t *next = (block_t *)
                    ((uint8_t *)(current + 1) + size);

                next->size = current->size - size - sizeof(block_t);
                next->next = current->next;
                next->free = 1;

                current->next = next;
                current->size = size;
            }

            current->free = 0;
            return (void *)(current + 1);
        }

        current = current->next;
    }

    return NULL;
}

void free(void *ptr) {
    if (!ptr)
        return;

    // Validate that pointer belongs to our heap
    if ((uint8_t *)ptr < heap + sizeof(block_t) ||
        (uint8_t *)ptr >= heap + HEAP_SIZE)
        return;

    block_t *block = ((block_t *)ptr) - 1;

    // Prevent double-free
    if (block->free)
        return;

    block->free = 1;

    // Merge adjacent free blocks
    block_t *current = head;

    while (current && current->next) {
        if (current->free && current->next->free) {
            current->size += sizeof(block_t) + current->next->size;
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}

uint64_t heap_used(void) {
    uint64_t used = 0;
    block_t *current = head;

    while (current) {
        if (!current->free)
            used += current->size;

        current = current->next;
    }

    return used;
}
