#ifndef VMM_H
#define VMM_H

#include "../../../lib/stdio.h"
#include "../../../lib/string.h"
#include "pmm.h"
#include "../io.h"

#include "../../../../common/fromboot.h"

#include "../cpu/msr/msr.h"


//#define PAGE_SIZE  0x1000ULL // Already defined in PMM
#define PAGE_MASK  (~(PAGE_SIZE - 1))

// Yes, AI :( I am tired.. I am trying my best
#define PTE_PRESENT  (1ULL << 0)   // Entry is valid
#define PTE_RW       (1ULL << 1)   // Writable; otherwise read-only
#define PTE_USER     (1ULL << 2)   // Accessible from user mode
#define PTE_PWT      (1ULL << 3)   // Page-level write-through
#define PTE_PCD      (1ULL << 4)   // Page-level cache-disable
#define PTE_ACCESSED (1ULL << 5)   // CPU has accessed this entry
#define PTE_DIRTY    (1ULL << 6)   // CPU has written through this entry
#define PTE_PS       (1ULL << 7)   // Page size (used for huge pages at applicable levels)
#define PTE_GLOBAL   (1ULL << 8)   // Not flushed from TLB on some address-space switches
#define PTE_NX       (1ULL << 63)  // Disable instruction execution (if NX is enabled)

#define PTE_ADDR_MASK 0x000FFFFFFFFFF000ULL

#define KHEAP_BASE       0xFFFFFFFE00000000ULL
#define PASSTHRU_BASE    0xFFFFFFFF80000000ULL
#define USER_SPACE_BASE  0x0000000000000000ULL

#define STACK_SIZE 4 * PAGE_SIZE // Or 16K for short

extern bool virtual_mem_initialized;

// per-process addresses

typedef struct {
    uint64_t pml4_phys;
    uint64_t* pml4_virt;
} address_space_t;

address_space_t* vcreate_addr_space(void);
void vdestroy_addr_space(address_space_t* space);
void vswitch_addr_space(address_space_t* space);
extern address_space_t kernel_addr_space;

void init_vmm(BootInfo *boot);

uint64_t valloc(bool zero);
void vfree(uint64_t virt_addr);

uint64_t vallocs(bool zero, uint64_t count);
void vfrees(uint64_t virt_addr, uint64_t count);
int vprotect(uint64_t virt_addr, uint64_t set, uint64_t clear);
void map_page(uint64_t phys_addr, uint64_t virt_addr, uint64_t pml4_phys);
uint64_t unmap_page(uint64_t virt_addr, uint64_t pml4_phys);
int map_user_page(uint64_t phys_addr, uint64_t virt_addr, uint64_t pml4_phys);
int unmap_user_page(uint64_t virt_addr, uint64_t pml4_phys);
int user_range_mapped(uint64_t virt_addr, uint64_t size);

extern uint64_t pml4_phys;
extern uint64_t pdpt_phys;
extern uint64_t pd_phys;
extern uint64_t pt_phys;

#endif // VMM_H
