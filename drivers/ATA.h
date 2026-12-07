#ifndef STATUSOS_ATA_H
#define STATUSOS_ATA_H

#include <stdint.h>
#include <stdbool.h>

bool ATAReadSectors(uint32_t LBA, uint8_t Count, void *Buffer);
bool ATAWriteSectors(uint32_t LBA, uint8_t Count, const void *Buffer);

#endif
