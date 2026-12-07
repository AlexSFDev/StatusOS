#ifndef PHYSICAL_MEMORY_H
#define PHYSICAL_MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include "../boot/limine.h"

#define PMM_PAGE_SIZE 4096ULL

bool PMMInitialize(struct limine_memmap_response *MemoryMap, uint64_t HHDMOffset);

uint64_t PMMAllocatePage(void);
bool PMMFreePage(uint64_t PhysicalAddress);

void *PMMPhysicalToVirtual(uint64_t PhysicalAddress);

uint64_t PMMGetTotalPages(void);
uint64_t PMMGetFreePages(void);

#endif
