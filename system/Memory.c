#include <stddef.h>

void *memcpy(void *Destination, const void *Source, size_t Size)
{
    unsigned char *Dest = Destination;
    const unsigned char *Src = Source;

    for (size_t Index = 0; Index < Size; Index++)
        Dest[Index] = Src[Index];

    return Destination;
}
