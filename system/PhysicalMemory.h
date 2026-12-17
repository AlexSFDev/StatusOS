#ifndef PHYSICAL_MEMORY_H
#define PHYSICAL_MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include "../boot/limine.h"

#define PMM_PAGE_SIZE 4096ULL

bool PMMInitialize(struct limine_memmap_response *MemoryMap, uint64_t HHDMOffset);

uint64_t PMMAllocatePage(void);
uint64_t PMMAllocatePages(uint64_t PageCount);

bool PMMFreePage(uint64_t PhysicalAddress);
bool PMMFreePages(uint64_t PhysicalAddress, uint64_t PageCount);

void *PMMPhysicalToVirtual(uint64_t PhysicalAddress);

uint64_t PMMGetTotalPages(void);
uint64_t PMMGetFreePages(void);

#endif
