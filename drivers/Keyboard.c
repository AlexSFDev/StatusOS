#include <stdint.h>

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

static const char KeyboardMap[128] =
{
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    '-', '=', '\b', '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u',
    'i', 'o', 'p', '[', ']', '\n', 0, 'a', 's', 'd', 'f', 'g',
    'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c',
    'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

static inline uint8_t ReadPort(uint16_t Port)
{
    uint8_t Value;
    __asm__ volatile ("inb %1, %0" : "=a"(Value) : "Nd"(Port));
    return Value;
}

char KeyboardReadCharacter(void)
{
    if (!(ReadPort(KEYBOARD_STATUS_PORT) & 1))
        return 0;

    uint8_t ScanCode = ReadPort(KEYBOARD_DATA_PORT);

    if (ScanCode & 0x80)
        return 0;

    return KeyboardMap[ScanCode];
}
