#include "ATA.h"

#define ATA_DATA       0x1F0
#define ATA_ERROR      0x1F1
#define ATA_SECTOR_CNT 0x1F2
#define ATA_LBA_LOW    0x1F3
#define ATA_LBA_MID    0x1F4
#define ATA_LBA_HIGH   0x1F5
#define ATA_DRIVE      0x1F6
#define ATA_STATUS     0x1F7
#define ATA_COMMAND    0x1F7
#define ATA_ALT_STATUS 0x3F6
#define ATA_CONTROL    0x3F6

#define ATA_CMD_READ   0x20
#define ATA_CMD_WRITE  0x30
#define ATA_CMD_FLUSH  0xE7

#define ATA_STATUS_BSY 0x80
#define ATA_STATUS_DRQ 0x08
#define ATA_STATUS_ERR 0x01
#define ATA_STATUS_DF  0x20

#define ATA_TIMEOUT 1000000

static inline uint8_t In8(uint16_t Port)
{
    uint8_t Value;

    __asm__ volatile ("inb %1, %0"
        : "=a"(Value)
        : "Nd"(Port));

    return Value;
}

static inline void Out8(uint16_t Port, uint8_t Value)
{
    __asm__ volatile ("outb %0, %1"
        :
        : "a"(Value), "Nd"(Port));
}

static inline uint16_t In16(uint16_t Port)
{
    uint16_t Value;

    __asm__ volatile ("inw %1, %0"
        : "=a"(Value)
        : "Nd"(Port));

    return Value;
}

static inline void Out16(uint16_t Port, uint16_t Value)
{
    __asm__ volatile ("outw %0, %1"
        :
        : "a"(Value), "Nd"(Port));
}

static void Delay400ns(void)
{
    for (int Index = 0; Index < 4; Index++)
        In8(ATA_ALT_STATUS);
}

static bool WaitReady(bool RequireData)
{
    for (uint32_t Index = 0; Index < ATA_TIMEOUT; Index++)
    {
        uint8_t Status = In8(ATA_STATUS);

        if (Status == 0 || Status == 0xFF)
            return false;

        if (Status & (ATA_STATUS_ERR | ATA_STATUS_DF))
            return false;

        if (!(Status & ATA_STATUS_BSY))
        {
            if (!RequireData || (Status & ATA_STATUS_DRQ))
                return true;
        }
    }

    return false;
}

static bool BeginTransfer(uint32_t LBA, uint8_t Count, uint8_t Command)
{
    if (!Count || LBA >= 0x10000000)
        return false;

    if (LBA + Count > 0x10000000)
        return false;

    if (!WaitReady(false))
        return false;

    Out8(ATA_DRIVE, 0xE0 | ((LBA >> 24) & 0x0F));
    Delay400ns();

    Out8(ATA_SECTOR_CNT, Count);
    Out8(ATA_LBA_LOW,  (uint8_t)LBA);
    Out8(ATA_LBA_MID,  (uint8_t)(LBA >> 8));
    Out8(ATA_LBA_HIGH, (uint8_t)(LBA >> 16));
    Out8(ATA_COMMAND, Command);

    return true;
}

bool ATAReadSectors(uint32_t LBA, uint8_t Count, void *Buffer)
{
    uint16_t *Words = (uint16_t *)Buffer;

    if (!BeginTransfer(LBA, Count, ATA_CMD_READ))
        return false;

    for (uint32_t Sector = 0; Sector < Count; Sector++)
    {
        if (!WaitReady(true))
            return false;

        for (uint32_t Word = 0; Word < 256; Word++)
            Words[Sector * 256 + Word] = In16(ATA_DATA);
    }

    return WaitReady(false);
}

bool ATAWriteSectors(uint32_t LBA, uint8_t Count, const void *Buffer)
{
    const uint16_t *Words = (const uint16_t *)Buffer;

    if (!BeginTransfer(LBA, Count, ATA_CMD_WRITE))
        return false;

    for (uint32_t Sector = 0; Sector < Count; Sector++)
    {
        if (!WaitReady(true))
            return false;

        for (uint32_t Word = 0; Word < 256; Word++)
            Out16(ATA_DATA, Words[Sector * 256 + Word]);
    }

    if (!WaitReady(false))
        return false;

    Out8(ATA_COMMAND, ATA_CMD_FLUSH);

    return WaitReady(false);
}
