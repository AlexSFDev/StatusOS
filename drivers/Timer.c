#include <stdint.h>

struct InterruptFrame
{
    uint64_t InstructionPointer;
    uint64_t CodeSegment;
    uint64_t Flags;
};

static volatile uint64_t SystemTicks = 0;

#define PIT_FREQUENCY 1193182
#define TIMER_FREQUENCY 100

uint64_t GetSystemTicks(void)
{
    return SystemTicks;
}

void TimerInitialize(void)
{
    uint16_t Divisor = PIT_FREQUENCY / TIMER_FREQUENCY;

    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"((uint8_t)0x36), "Nd"((uint16_t)0x43)
    );

    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"((uint8_t)(Divisor & 0xFF)), "Nd"((uint16_t)0x40)
    );

    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"((uint8_t)(Divisor >> 8)), "Nd"((uint16_t)0x40)
    );

    __asm__ volatile ("sti");
}

__attribute__((interrupt))
void TimerInterrupt(struct InterruptFrame *Frame)
{
    (void)Frame;

    SystemTicks++;

    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"((uint8_t)0x20), "Nd"((uint16_t)0x20)
    );
}
