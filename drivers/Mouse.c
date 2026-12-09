#include <stdint.h>
#include <stdbool.h>

#define MOUSE_DATA_PORT       0x60
#define MOUSE_STATUS_PORT     0x64
#define MOUSE_COMMAND_PORT    0x64

#define MOUSE_PACKET_SIZE     3
#define MOUSE_POLL_LIMIT      16

extern void MouseMove(int32_t X, int32_t Y);

static uint8_t MousePacket[MOUSE_PACKET_SIZE];
static uint8_t MousePacketIndex = 0;
static uint8_t MouseButtons = 0;

static uint8_t ReadPort(uint16_t Port)
{
    uint8_t Value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(Value)
        : "Nd"(Port)
    );

    return Value;
}

static void WritePort(uint16_t Port, uint8_t Value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(Value), "Nd"(Port)
    );
}

static bool WaitInputBuffer(void)
{
    for (uint32_t Count = 0; Count < 100000; Count++)
    {
        if (!(ReadPort(MOUSE_STATUS_PORT) & 0x02))
            return true;
    }

    return false;
}

static bool WaitOutputBuffer(void)
{
    for (uint32_t Count = 0; Count < 100000; Count++)
    {
        if (ReadPort(MOUSE_STATUS_PORT) & 0x01)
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

    uint8_t Response = ReadPort(MOUSE_DATA_PORT);

    return Response == 0xFA;
}

bool MouseInitialize(void)
{
    MousePacketIndex = 0;
    MouseButtons = 0;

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
    MouseButtons = 0;

    return true;
}

void MousePoll(void)
{
    for (uint32_t Count = 0; Count < MOUSE_POLL_LIMIT; Count++)
    {
        uint8_t Status = ReadPort(MOUSE_STATUS_PORT);

        if (!(Status & 0x01))
            return;

        if (!(Status & 0x20))
            return;

        uint8_t Data = ReadPort(MOUSE_DATA_PORT);

        if (MousePacketIndex == 0)
        {
            if (!(Data & 0x08))
                continue;
        }

        MousePacket[MousePacketIndex++] = Data;

        if (MousePacketIndex < MOUSE_PACKET_SIZE)
            continue;

        MousePacketIndex = 0;

        if (MousePacket[0] & 0xC0)
            continue;

        MouseButtons = MousePacket[0] & 0x07;

        int32_t X = (int8_t)MousePacket[1];
        int32_t Y = (int8_t)MousePacket[2];

        MouseMove(X, -Y);
    }
}

uint8_t MouseGetButtons(void)
{
    return MouseButtons;
}
