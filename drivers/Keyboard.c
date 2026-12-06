#include <stdint.h>
#include <stdbool.h>

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

extern void MousePoll(void);

typedef enum
{
    KEYBOARD_LAYOUT_UK,
    KEYBOARD_LAYOUT_US
} KeyboardLayout;

static KeyboardLayout CurrentLayout = KEYBOARD_LAYOUT_UK;

void KeyboardSetLayout(KeyboardLayout Layout)
{
    CurrentLayout = Layout;
}

static bool LeftShift = false;
static bool RightShift = false;

static const char KeyboardMap[128] =
{
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    '-', '=', '\b', '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u',
    'i', 'o', 'p', '[', ']', '\n', 0, 'a', 's', 'd', 'f', 'g',
    'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c',
    'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

static const char ShiftMap[128] =
{
    0, 27, '!', '"', '#', '$', '%', '^', '&', '*', '(', ')',
    '_', '+', '\b', '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U',
    'I', 'O', 'P', '{', '}', '\n', 0, 'A', 'S', 'D', 'F', 'G',
    'H', 'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C',
    'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' '
};

static inline uint8_t ReadPort(uint16_t Port)
{
    uint8_t Value;
    __asm__ volatile ("inb %1, %0" : "=a"(Value) : "Nd"(Port));
    return Value;
}

char KeyboardReadCharacter(void)
{
    MousePoll();

    if (!(ReadPort(KEYBOARD_STATUS_PORT) & 1))
        return 0;

    if (ReadPort(KEYBOARD_STATUS_PORT) & 0x20)
    {
        MousePoll();
        return 0;
    }

    uint8_t ScanCode = ReadPort(KEYBOARD_DATA_PORT);

    if (ScanCode == 0x2A)
    {
        LeftShift = true;
        return 0;
    }

    if (ScanCode == 0x36)
    {
        RightShift = true;
        return 0;
    }

    if (ScanCode == 0xAA)
    {
        LeftShift = false;
        return 0;
    }

    if (ScanCode == 0xB6)
    {
        RightShift = false;
        return 0;
    }

    if (ScanCode & 0x80)
        return 0;

    if (ScanCode >= sizeof(KeyboardMap))
        return 0;

    bool Shift = LeftShift || RightShift;

    if (CurrentLayout == KEYBOARD_LAYOUT_UK)
    {
        if (ScanCode == 0x03 && Shift)
            return '"';

        if (ScanCode == 0x28)
            return Shift ? '@' : '\'';

        if (ScanCode == 0x2B)
            return Shift ? '~' : '#';
    }
    else
    {
        if (ScanCode == 0x03 && Shift)
            return '@';

        if (ScanCode == 0x28)
            return Shift ? '"' : '\'';

        if (ScanCode == 0x2B)
            return Shift ? '|' : '\\';
    }

    if (Shift)
    {
        char Character = ShiftMap[ScanCode];

        if (Character)
            return Character;
    }

    return KeyboardMap[ScanCode];
}
