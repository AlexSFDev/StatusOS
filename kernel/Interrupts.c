#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

struct InterruptFrame
{
    uint64_t InstructionPointer;
    uint64_t CodeSegment;
    uint64_t Flags;
};

extern void Print(const char *Text);
extern void PrintLine(const char *Text);
extern void TimerInterrupt(struct InterruptFrame *Frame);

struct IDTEntry
{
    uint16_t OffsetLow;
    uint16_t Selector;
    uint8_t IST;
    uint8_t Attributes;
    uint16_t OffsetMiddle;
    uint32_t OffsetHigh;
    uint32_t Reserved;
} __attribute__((packed));

struct IDTPointer
{
    uint16_t Limit;
    uint64_t Base;
} __attribute__((packed));

static struct IDTEntry IDT[256] __attribute__((aligned(16)));

static void Halt(void)
{
    for (;;)
        __asm__ volatile ("cli; hlt");
}

static void PrintNumber(uint64_t Number)
{
    char Buffer[21];
    size_t Index = 0;

    if (Number == 0)
    {
        Print("0");
        return;
    }

    while (Number > 0)
    {
        Buffer[Index++] = '0' + (Number % 10);
        Number /= 10;
    }

    while (Index > 0)
        Print((char[]){Buffer[--Index], '\0'});
}

static void KernelPanic(uint64_t Vector, uint64_t ErrorCode, bool HasError)
{
    __asm__ volatile ("cli");

    PrintLine("");
    PrintLine("================================");
    PrintLine("          KERNEL PANIC          ");
    PrintLine("================================");

    Print("CPU Exception: ");
    PrintNumber(Vector);
    PrintLine("");

    if (HasError)
    {
        Print("Error Code: ");
        PrintNumber(ErrorCode);
        PrintLine("");
    }

    PrintLine("");
    PrintLine("StatusOS has halted.");

    Halt();
}

#define DEFINE_EXCEPTION_NO_ERROR(Number) \
    __attribute__((interrupt)) \
    static void Exception##Number(struct InterruptFrame *Frame) \
    { \
        (void)Frame; \
        KernelPanic(Number, 0, false); \
    }

#define DEFINE_EXCEPTION_ERROR(Number) \
    __attribute__((interrupt)) \
    static void Exception##Number( \
        struct InterruptFrame *Frame, uint64_t ErrorCode) \
    { \
        (void)Frame; \
        KernelPanic(Number, ErrorCode, true); \
    }

DEFINE_EXCEPTION_NO_ERROR(0)
DEFINE_EXCEPTION_NO_ERROR(1)
DEFINE_EXCEPTION_NO_ERROR(2)
DEFINE_EXCEPTION_NO_ERROR(3)
DEFINE_EXCEPTION_NO_ERROR(4)
DEFINE_EXCEPTION_NO_ERROR(5)
DEFINE_EXCEPTION_NO_ERROR(6)
DEFINE_EXCEPTION_NO_ERROR(7)

DEFINE_EXCEPTION_ERROR(8)
DEFINE_EXCEPTION_NO_ERROR(9)
DEFINE_EXCEPTION_ERROR(10)
DEFINE_EXCEPTION_ERROR(11)
DEFINE_EXCEPTION_ERROR(12)
DEFINE_EXCEPTION_ERROR(13)
DEFINE_EXCEPTION_ERROR(14)
DEFINE_EXCEPTION_NO_ERROR(15)
DEFINE_EXCEPTION_NO_ERROR(16)
DEFINE_EXCEPTION_ERROR(17)
DEFINE_EXCEPTION_NO_ERROR(18)
DEFINE_EXCEPTION_NO_ERROR(19)
DEFINE_EXCEPTION_NO_ERROR(20)
DEFINE_EXCEPTION_ERROR(21)
DEFINE_EXCEPTION_NO_ERROR(22)
DEFINE_EXCEPTION_NO_ERROR(23)
DEFINE_EXCEPTION_NO_ERROR(24)
DEFINE_EXCEPTION_NO_ERROR(25)
DEFINE_EXCEPTION_NO_ERROR(26)
DEFINE_EXCEPTION_NO_ERROR(27)
DEFINE_EXCEPTION_NO_ERROR(28)
DEFINE_EXCEPTION_ERROR(29)
DEFINE_EXCEPTION_ERROR(30)
DEFINE_EXCEPTION_NO_ERROR(31)

__attribute__((interrupt))
static void UnexpectedInterrupt(struct InterruptFrame *Frame)
{
    (void)Frame;
    KernelPanic(255, 0, false);
}

static void SetIDTGate(uint8_t Vector, uintptr_t Address, uint16_t CodeSegment)
{
    IDT[Vector].OffsetLow = Address & 0xFFFF;
    IDT[Vector].Selector = CodeSegment;
    IDT[Vector].IST = 0;
    IDT[Vector].Attributes = 0x8E;
    IDT[Vector].OffsetMiddle = (Address >> 16) & 0xFFFF;
    IDT[Vector].OffsetHigh = (Address >> 32) & 0xFFFFFFFF;
    IDT[Vector].Reserved = 0;
}

static void PICWrite(uint16_t Port, uint8_t Value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(Value), "Nd"(Port)
    );

    __asm__ volatile ("outb %%al, $0x80" : : "a"((uint8_t)0));
}

static void PICRemap(void)
{
    PICWrite(0x20, 0x11);
    PICWrite(0xA0, 0x11);

    PICWrite(0x21, 0x20);
    PICWrite(0xA1, 0x28);

    PICWrite(0x21, 0x04);
    PICWrite(0xA1, 0x02);

    PICWrite(0x21, 0x01);
    PICWrite(0xA1, 0x01);

    PICWrite(0x21, 0xFE);
    PICWrite(0xA1, 0xFF);
}

static void LocalAPICDisable(void)
{
    uint32_t Low;
    uint32_t High;

    __asm__ volatile (
        "rdmsr"
        : "=a"(Low), "=d"(High)
        : "c"(0x1B)
    );

    Low &= ~(1u << 11);
    Low &= ~(1u << 10);

    __asm__ volatile (
        "wrmsr"
        :
        : "a"(Low), "d"(High), "c"(0x1B)
    );
}

void InterruptsInitialize(void)
{
    __asm__ volatile ("cli");
    LocalAPICDisable();

    uint16_t CodeSegment;
    __asm__ volatile ("mov %%cs, %0" : "=r"(CodeSegment));

    for (uint16_t Vector = 0; Vector < 256; Vector++)
    {
        IDT[Vector].Selector = CodeSegment;
        SetIDTGate(Vector, (uintptr_t)UnexpectedInterrupt, CodeSegment);
    }

    SetIDTGate(0,  (uintptr_t)Exception0,  CodeSegment);
    SetIDTGate(1,  (uintptr_t)Exception1,  CodeSegment);
    SetIDTGate(2,  (uintptr_t)Exception2,  CodeSegment);
    SetIDTGate(3,  (uintptr_t)Exception3,  CodeSegment);
    SetIDTGate(4,  (uintptr_t)Exception4,  CodeSegment);
    SetIDTGate(5,  (uintptr_t)Exception5,  CodeSegment);
    SetIDTGate(6,  (uintptr_t)Exception6,  CodeSegment);
    SetIDTGate(7,  (uintptr_t)Exception7,  CodeSegment);
    SetIDTGate(8,  (uintptr_t)Exception8,  CodeSegment);
    SetIDTGate(9,  (uintptr_t)Exception9,  CodeSegment);
    SetIDTGate(10, (uintptr_t)Exception10, CodeSegment);
    SetIDTGate(11, (uintptr_t)Exception11, CodeSegment);
    SetIDTGate(12, (uintptr_t)Exception12, CodeSegment);
    SetIDTGate(13, (uintptr_t)Exception13, CodeSegment);
    SetIDTGate(14, (uintptr_t)Exception14, CodeSegment);
    SetIDTGate(15, (uintptr_t)Exception15, CodeSegment);
    SetIDTGate(16, (uintptr_t)Exception16, CodeSegment);
    SetIDTGate(17, (uintptr_t)Exception17, CodeSegment);
    SetIDTGate(18, (uintptr_t)Exception18, CodeSegment);
    SetIDTGate(19, (uintptr_t)Exception19, CodeSegment);
    SetIDTGate(20, (uintptr_t)Exception20, CodeSegment);
    SetIDTGate(21, (uintptr_t)Exception21, CodeSegment);
    SetIDTGate(22, (uintptr_t)Exception22, CodeSegment);
    SetIDTGate(23, (uintptr_t)Exception23, CodeSegment);
    SetIDTGate(24, (uintptr_t)Exception24, CodeSegment);
    SetIDTGate(25, (uintptr_t)Exception25, CodeSegment);
    SetIDTGate(26, (uintptr_t)Exception26, CodeSegment);
    SetIDTGate(27, (uintptr_t)Exception27, CodeSegment);
    SetIDTGate(28, (uintptr_t)Exception28, CodeSegment);
    SetIDTGate(29, (uintptr_t)Exception29, CodeSegment);
    SetIDTGate(30, (uintptr_t)Exception30, CodeSegment);
    SetIDTGate(31, (uintptr_t)Exception31, CodeSegment);
    SetIDTGate(32, (uintptr_t)TimerInterrupt, CodeSegment);

    struct IDTPointer Pointer =
    {
        .Limit = sizeof(IDT) - 1,
        .Base = (uint64_t)(uintptr_t)IDT
    };

    __asm__ volatile ("lidt %0" : : "m"(Pointer) : "memory");

    PICRemap();
}
