#ifndef HEAP_H
#define HEAP_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

bool HeapInitialize(void);

void *HeapAllocate(size_t Size);
void *HeapCalloc(size_t Count, size_t Size);
bool HeapFree(void *Address);

uint64_t HeapGetUsedBytes(void);
uint64_t HeapGetFreeBytes(void);
uint64_t HeapGetPageCount(void);

#endif
