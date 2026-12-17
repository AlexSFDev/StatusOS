#include "PhysicalMemory.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define PMM_MAX_PHYSICAL_MEMORY (4ULL * 1024 * 1024 * 1024)
#define PMM_MAX_PAGES (PMM_MAX_PHYSICAL_MEMORY / PMM_PAGE_SIZE)
#define PMM_BITMAP_SIZE (PMM_MAX_PAGES / 8)

static uint8_t PhysicalMemoryBitmap[PMM_BITMAP_SIZE];
static uint8_t UsableMemoryBitmap[PMM_BITMAP_SIZE];

static uint64_t TotalPages;
static uint64_t FreePages;
static uint64_t AllocationCursor;
static uint64_t HHDMOffset;

static bool PageIsUsed(uint64_t Page)
{
    return (PhysicalMemoryBitmap[Page / 8] &
        (1U << (Page % 8))) != 0;
}

static bool PageIsUsable(uint64_t Page)
{
    return (UsableMemoryBitmap[Page / 8] &
        (1U << (Page % 8))) != 0;
}

static void SetPageUsable(uint64_t Page)
{
    UsableMemoryBitmap[Page / 8] |=
        (uint8_t)(1U << (Page % 8));
}

static void SetPageUsed(uint64_t Page)
{
    PhysicalMemoryBitmap[Page / 8] |=
        (uint8_t)(1U << (Page % 8));
}

static void SetPageFree(uint64_t Page)
{
    PhysicalMemoryBitmap[Page / 8] &=
        (uint8_t)~(1U << (Page % 8));
}

static uint64_t FindContiguousRun(
    uint64_t Start,
    uint64_t End,
    uint64_t Count)
{
    if (Count == 0 || Start >= End || Count > End - Start)
        return 0;

    uint64_t LastCandidate = End - Count;

    for (uint64_t Candidate = Start;
         Candidate <= LastCandidate;)
    {
        uint64_t Offset = 0;

        while (Offset < Count)
        {
            uint64_t Page = Candidate + Offset;

            if (!PageIsUsable(Page) || PageIsUsed(Page))
                break;

            Offset++;
        }

        if (Offset == Count)
            return Candidate;

        Candidate += Offset + 1;
    }

    return 0;
}

bool PMMInitialize(
    struct limine_memmap_response *MemoryMap,
    uint64_t Offset)
{
    if (MemoryMap == NULL || MemoryMap->entries == NULL)
        return false;

    for (uint64_t Index = 0; Index < PMM_BITMAP_SIZE; Index++)
    {
        PhysicalMemoryBitmap[Index] = 0xFF;
        UsableMemoryBitmap[Index] = 0;
    }

    HHDMOffset = Offset;
    TotalPages = 0;
    FreePages = 0;
    AllocationCursor = 1;

    for (uint64_t Index = 0;
         Index < MemoryMap->entry_count;
         Index++)
    {
        struct limine_memmap_entry *Entry =
            MemoryMap->entries[Index];

        if (Entry == NULL ||
            Entry->type != LIMINE_MEMMAP_USABLE)
            continue;

        if (Entry->base >= PMM_MAX_PHYSICAL_MEMORY)
            continue;

        uint64_t End = Entry->base + Entry->length;

        if (End < Entry->base ||
            End > PMM_MAX_PHYSICAL_MEMORY)
        {
            End = PMM_MAX_PHYSICAL_MEMORY;
        }

        uint64_t FirstPage =
            (Entry->base + PMM_PAGE_SIZE - 1) / PMM_PAGE_SIZE;

        uint64_t LastPage = End / PMM_PAGE_SIZE;

        if (FirstPage >= PMM_MAX_PAGES)
            continue;

        if (LastPage > PMM_MAX_PAGES)
            LastPage = PMM_MAX_PAGES;

        for (uint64_t Page = FirstPage;
             Page < LastPage;
             Page++)
        {
            if (!PageIsUsable(Page))
            {
                SetPageUsable(Page);
                SetPageFree(Page);

                FreePages++;
                TotalPages++;
            }
        }
    }

    SetPageUsed(0);

    if (PageIsUsable(0) && FreePages > 0)
        FreePages--;

    return FreePages > 0;
}

uint64_t PMMAllocatePages(uint64_t PageCount)
{
    if (PageCount == 0 ||
        PageCount > FreePages ||
        PageCount >= PMM_MAX_PAGES)
    {
        return 0;
    }

    uint64_t FirstPage = FindContiguousRun(
        AllocationCursor,
        PMM_MAX_PAGES,
        PageCount);

    if (FirstPage == 0 && AllocationCursor > 1)
    {
        FirstPage = FindContiguousRun(
            1,
            AllocationCursor,
            PageCount);
    }

    if (FirstPage == 0)
        return 0;

    for (uint64_t Offset = 0;
         Offset < PageCount;
         Offset++)
    {
        SetPageUsed(FirstPage + Offset);
    }

    FreePages -= PageCount;

    AllocationCursor = FirstPage + PageCount;

    if (AllocationCursor >= PMM_MAX_PAGES)
        AllocationCursor = 1;

    return FirstPage * PMM_PAGE_SIZE;
}

uint64_t PMMAllocatePage(void)
{
    return PMMAllocatePages(1);
}

bool PMMFreePages(
    uint64_t PhysicalAddress,
    uint64_t PageCount)
{
    if (PhysicalAddress == 0 ||
        PhysicalAddress % PMM_PAGE_SIZE != 0 ||
        PageCount == 0)
    {
        return false;
    }

    uint64_t FirstPage = PhysicalAddress / PMM_PAGE_SIZE;

    if (FirstPage >= PMM_MAX_PAGES ||
        PageCount > PMM_MAX_PAGES - FirstPage)
    {
        return false;
    }

    for (uint64_t Offset = 0;
         Offset < PageCount;
         Offset++)
    {
        uint64_t Page = FirstPage + Offset;

        if (!PageIsUsable(Page) || !PageIsUsed(Page))
            return false;
    }

    for (uint64_t Offset = 0;
         Offset < PageCount;
         Offset++)
    {
        SetPageFree(FirstPage + Offset);
    }

    FreePages += PageCount;

    return true;
}

bool PMMFreePage(uint64_t PhysicalAddress)
{
    return PMMFreePages(PhysicalAddress, 1);
}

void *PMMPhysicalToVirtual(uint64_t PhysicalAddress)
{
    if (PhysicalAddress > UINT64_MAX - HHDMOffset)
        return NULL;

    return (void *)(uintptr_t)(PhysicalAddress + HHDMOffset);
}

uint64_t PMMGetTotalPages(void)
{
    return TotalPages;
}

uint64_t PMMGetFreePages(void)
{
    return FreePages;
}
