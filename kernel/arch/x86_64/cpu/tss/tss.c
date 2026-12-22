#include "tss.h"

struct tss_t tss;

void init_tss() {
    uintptr_t rsp;
    __asm__ volatile ("mov %%rsp, %0" : "=r"(rsp));

    tss.rsp0 = rsp & ~0xFULL;
    tss.ist1 = 0;
    tss.ist2 = 0;
    tss.ist3 = 0;
    tss.ist4 = 0;
    tss.ist5 = 0;
    tss.ist6 = 0;
    tss.ist7 = 0;

    tss.iomap_base = sizeof(tss);
}

void set_tss_rsp0(uint64_t rsp0)
{
    tss.rsp0 = rsp0 & ~0xFULL;
}

