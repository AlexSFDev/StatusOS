#include <stdint.h>
#include <stdbool.h>

#define MOUSE_DATA_PORT 0x60
#define MOUSE_STATUS_PORT 0x64
#define MOUSE_COMMAND_PORT 0x64

extern void MouseMove(int32_t X, int32_t Y);

static uint8_t MousePacket[3];
static uint8_t MousePacketIndex = 0;

static uint8_t ReadPort(uint16_t Port)
{
    uint8_t Value;
    __asm__ volatile ("inb %1, %0" : "=a"(Value) : "Nd"(Port));
    return Value;
}

static void WritePort(uint16_t Port, uint8_t Value)
{
    __asm__ volatile ("outb %0, %1" :: "a"(Value), "Nd"(Port));
}

static bool WaitInputBuffer(void)
{
    for (uint32_t Count = 0; Count < 100000; Count++)
    {
        if (!(ReadPort(MOUSE_STATUS_PORT) & 2))
            return true;
    }

    return false;
}

static bool WaitOutputBuffer(void)
{
    for (uint32_t Count = 0; Count < 100000; Count++)
    {
        if (ReadPort(MOUSE_STATUS_PORT) & 1)
            return true;
    }

    return false;
}

static bool SendMouseCommand(uint8_t Command)
{
    if (!WaitInputBuffer())
        return false;

    WritePort(MOUSE_COMMAND_PORT, 0xD4);

    if (!WaitInputBuffer())
        return false;

    WritePort(MOUSE_DATA_PORT, Command);

    if (!WaitOutputBuffer())
        return false;

    return ReadPort(MOUSE_DATA_PORT) == 0xFA;
}

bool MouseInitialize(void)
{
    if (!WaitInputBuffer())
        return false;

    WritePort(MOUSE_COMMAND_PORT, 0xA8);

    if (!WaitInputBuffer())
        return false;

    WritePort(MOUSE_COMMAND_PORT, 0x20);

    if (!WaitOutputBuffer())
        return false;

    uint8_t ControllerConfig = ReadPort(MOUSE_DATA_PORT);

    ControllerConfig &= ~(1 << 5);
    ControllerConfig &= ~(1 << 1);

    if (!WaitInputBuffer())
        return false;

    WritePort(MOUSE_COMMAND_PORT, 0x60);

    if (!WaitInputBuffer())
        return false;

    WritePort(MOUSE_DATA_PORT, ControllerConfig);

    if (!SendMouseCommand(0xF6))
        return false;

    if (!SendMouseCommand(0xF4))
        return false;

    MousePacketIndex = 0;
    return true;
}

void MousePoll(void)
{
    uint8_t Status = ReadPort(MOUSE_STATUS_PORT);

    if (!(Status & 1) || !(Status & 0x20))
        return;

    uint8_t Data = ReadPort(MOUSE_DATA_PORT);

    if (MousePacketIndex == 0 && !(Data & 0x08))
        return;

    MousePacket[MousePacketIndex++] = Data;

    if (MousePacketIndex < 3)
        return;

    MousePacketIndex = 0;

    if (MousePacket[0] & 0xC0)
        return;

    int32_t X = (int8_t)MousePacket[1];
    int32_t Y = (int8_t)MousePacket[2];

    MouseMove(X, -Y);
}
