#include "Heap.h"
#include "PhysicalMemory.h"

static void HeapZeroMemory(void *Memory, size_t Size)
{
    uint8_t *Bytes = (uint8_t *)Memory;

    for (size_t Index = 0; Index < Size; Index++)
        Bytes[Index] = 0;
}

#define HEAP_PAGE_SIZE PMM_PAGE_SIZE
#define HEAP_ALIGNMENT 16ULL

typedef struct HeapBlock HeapBlock;
typedef struct HeapPage HeapPage;

struct HeapBlock
{
    size_t Size;
    bool Free;
    HeapBlock *Next;
    HeapBlock *Previous;
    uint64_t Reserved[2];
};

struct HeapPage
{
    uint64_t PhysicalAddress;
    HeapPage *Next;
    HeapBlock *FirstBlock;
};

static HeapPage *HeapPages;
static uint64_t HeapUsedBytes;
static uint64_t HeapPageCount;
static bool HeapReady;

static size_t AlignSize(size_t Size)
{
    return (Size + HEAP_ALIGNMENT - 1) &
        ~(size_t)(HEAP_ALIGNMENT - 1);
}

static uintptr_t AlignAddress(uintptr_t Address)
{
    return (Address + HEAP_ALIGNMENT - 1) &
        ~(uintptr_t)(HEAP_ALIGNMENT - 1);
}

static HeapPage *CreateHeapPage(void)
{
    uint64_t PhysicalAddress = PMMAllocatePage();

    if (PhysicalAddress == 0)
        return NULL;

    HeapPage *Page =
        (HeapPage *)PMMPhysicalToVirtual(PhysicalAddress);

    if (Page == NULL)
    {
        PMMFreePage(PhysicalAddress);
        return NULL;
    }

    HeapZeroMemory(Page, HEAP_PAGE_SIZE);

    Page->PhysicalAddress = PhysicalAddress;

    uintptr_t BlockAddress = AlignAddress(
        (uintptr_t)Page + sizeof(HeapPage));

    HeapBlock *Block = (HeapBlock *)BlockAddress;

    Block->Size = HEAP_PAGE_SIZE -
        (BlockAddress - (uintptr_t)Page) -
        sizeof(HeapBlock);

    Block->Free = true;
    Block->Next = NULL;
    Block->Previous = NULL;

    Page->FirstBlock = Block;
    Page->Next = HeapPages;
    HeapPages = Page;

    HeapPageCount++;

    return Page;
}

bool HeapInitialize(void)
{
    HeapPages = NULL;
    HeapUsedBytes = 0;
    HeapPageCount = 0;
    HeapReady = true;

    return true;
}

void *HeapAllocate(size_t Size)
{
    if (!HeapReady || Size == 0)
        return NULL;

    if (Size > SIZE_MAX - (HEAP_ALIGNMENT - 1))
        return NULL;

    Size = AlignSize(Size);

    for (;;)
    {
        for (HeapPage *Page = HeapPages;
             Page != NULL;
             Page = Page->Next)
        {
            for (HeapBlock *Block = Page->FirstBlock;
                 Block != NULL;
                 Block = Block->Next)
            {
                if (!Block->Free || Block->Size < Size)
                    continue;

                size_t Remaining = Block->Size - Size;

                if (Remaining >=
                    sizeof(HeapBlock) + HEAP_ALIGNMENT)
                {
                    uintptr_t NewAddress =
                        (uintptr_t)(Block + 1) + Size;

                    HeapBlock *NewBlock =
                        (HeapBlock *)NewAddress;

                    NewBlock->Size =
                        Remaining - sizeof(HeapBlock);

                    NewBlock->Free = true;
                    NewBlock->Next = Block->Next;
                    NewBlock->Previous = Block;

                    if (NewBlock->Next != NULL)
                        NewBlock->Next->Previous = NewBlock;

                    Block->Next = NewBlock;
                    Block->Size = Size;
                }

                Block->Free = false;
                HeapUsedBytes += Block->Size;

                return Block + 1;
            }
        }

        if (CreateHeapPage() == NULL)
            return NULL;
    }
}

void *HeapCalloc(size_t Count, size_t Size)
{
    if (Count == 0 || Size == 0)
        return NULL;

    if (Count > SIZE_MAX / Size)
        return NULL;

    size_t TotalSize = Count * Size;

    void *Memory = HeapAllocate(TotalSize);

    if (Memory != NULL)
        HeapZeroMemory(Memory, TotalSize);

    return Memory;
}

bool HeapFree(void *Address)
{
    if (!HeapReady || Address == NULL)
        return false;

    for (HeapPage *Page = HeapPages;
         Page != NULL;
         Page = Page->Next)
    {
        for (HeapBlock *Block = Page->FirstBlock;
             Block != NULL;
             Block = Block->Next)
        {
            if ((void *)(Block + 1) != Address)
                continue;

            if (Block->Free)
                return false;

            Block->Free = true;
            HeapUsedBytes -= Block->Size;

            if (Block->Next != NULL && Block->Next->Free)
            {
                HeapBlock *Next = Block->Next;

                Block->Size +=
                    sizeof(HeapBlock) + Next->Size;

                Block->Next = Next->Next;

                if (Block->Next != NULL)
                    Block->Next->Previous = Block;
            }

            if (Block->Previous != NULL &&
                Block->Previous->Free)
            {
                HeapBlock *Previous = Block->Previous;

                Previous->Size +=
                    sizeof(HeapBlock) + Block->Size;

                Previous->Next = Block->Next;

                if (Previous->Next != NULL)
                    Previous->Next->Previous = Previous;
            }

            if (Page->FirstBlock->Free &&
                Page->FirstBlock->Next == NULL &&
                HeapPageCount > 1)
            {
                HeapPage **Link = &HeapPages;

                while (*Link != NULL && *Link != Page)
                    Link = &(*Link)->Next;

                if (*Link != Page)
                    return false;

                *Link = Page->Next;

                uint64_t PhysicalAddress =
                    Page->PhysicalAddress;

                if (PMMFreePage(PhysicalAddress))
                {
                    HeapPageCount--;
                    return true;
                }

                Page->Next = HeapPages;
                HeapPages = Page;

                return false;
            }

            return true;
        }
    }

    return false;
}

uint64_t HeapGetUsedBytes(void)
{
    return HeapUsedBytes;
}

uint64_t HeapGetFreeBytes(void)
{
    uint64_t FreeBytes = 0;

    for (HeapPage *Page = HeapPages;
         Page != NULL;
         Page = Page->Next)
    {
        for (HeapBlock *Block = Page->FirstBlock;
             Block != NULL;
             Block = Block->Next)
        {
            if (Block->Free)
                FreeBytes += Block->Size;
        }
    }

    return FreeBytes;
}

uint64_t HeapGetPageCount(void)
{
    return HeapPageCount;
}
