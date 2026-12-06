#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../boot/limine.h"

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((volatile uint16_t *)0xB8000)

extern void ShellStart(void);

typedef enum
{
    COLOR_BLACK = 0,
    COLOR_RED = 4,
    COLOR_LIGHT_GREY = 7,
    COLOR_WHITE = 15
} ScreenColor;

static size_t CursorX = 0;
static size_t CursorY = 0;
static uint8_t ScreenColorValue = COLOR_WHITE;

static uint16_t MakeCharacter(char Character, uint8_t Color)
{
    return (uint16_t)Character | ((uint16_t)Color << 8);
}

void ClearScreen(void)
{
    for (size_t Y = 0; Y < VGA_HEIGHT; Y++)
    {
        for (size_t X = 0; X < VGA_WIDTH; X++)
        {
            VGA_MEMORY[Y * VGA_WIDTH + X] =
                MakeCharacter(' ', ScreenColorValue);
        }
    }

    CursorX = 0;
    CursorY = 0;
}

static void PutCharacter(char Character)
{
    if (Character == '\n')
    {
        CursorX = 0;
        CursorY++;
        return;
    }

    VGA_MEMORY[CursorY * VGA_WIDTH + CursorX] =
        MakeCharacter(Character, ScreenColorValue);

    CursorX++;

    if (CursorX >= VGA_WIDTH)
    {
        CursorX = 0;
        CursorY++;
    }

    if (CursorY >= VGA_HEIGHT)
    {
        CursorY = 0;
    }
}

void Print(const char *Text)
{
    while (*Text)
    {
        PutCharacter(*Text++);
    }
}

void PrintLine(const char *Text)
{
    Print(Text);
    PutCharacter('\n');
}

static void KernelMain(void)
{
    ScreenColorValue = COLOR_LIGHT_GREY;
    ClearScreen();

    ScreenColorValue = COLOR_RED;
    PrintLine("=========================================");
    PrintLine("             STATUSOS KERNEL             ");
    PrintLine("=========================================");

    ScreenColorValue = COLOR_WHITE;
    PrintLine("");
    PrintLine("StatusOS has started.");
    PrintLine("Kernel core initialised.");
    PrintLine("");
    PrintLine("StatusFire Phone - Native Operating System");
    PrintLine("");
    ShellStart();
}

__attribute__((used, section(".limine_requests")))
static volatile uint64_t LimineBaseRevision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request FramebufferRequest =
{
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t LimineRequestsStart[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t LimineRequestsEnd[] =
    LIMINE_REQUESTS_END_MARKER;

static void Halt(void)
{
    for (;;)
    {
        __asm__ volatile ("cli; hlt");
    }
}

static uint32_t Channel(
    uint8_t Value,
    uint8_t MaskSize,
    uint8_t MaskShift)
{
    uint64_t Maximum = ((uint64_t)1 << MaskSize) - 1;

    return (uint32_t)(
        ((uint64_t)Value * Maximum / 255) << MaskShift
    );
}

static uint32_t MakePixel(
    struct limine_framebuffer *Framebuffer,
    uint8_t Red,
    uint8_t Green,
    uint8_t Blue)
{
    return Channel(
        Red,
        Framebuffer->red_mask_size,
        Framebuffer->red_mask_shift
    )
    | Channel(
        Green,
        Framebuffer->green_mask_size,
        Framebuffer->green_mask_shift
    )
    | Channel(
        Blue,
        Framebuffer->blue_mask_size,
        Framebuffer->blue_mask_shift
    );
}

static void PutPixel(
    struct limine_framebuffer *Framebuffer,
    uint64_t X,
    uint64_t Y,
    uint32_t Color)
{
    if (X >= Framebuffer->width || Y >= Framebuffer->height)
        return;

    volatile uint32_t *Pixels =
        (volatile uint32_t *)Framebuffer->address;

    Pixels[Y * (Framebuffer->pitch / 4) + X] = Color;
}

static void FillRectangle(
    struct limine_framebuffer *Framebuffer,
    uint64_t X,
    uint64_t Y,
    uint64_t Width,
    uint64_t Height,
    uint32_t Color)
{
    for (uint64_t Row = Y;
         Row < Y + Height && Row < Framebuffer->height;
         Row++)
    {
        for (uint64_t Column = X;
             Column < X + Width && Column < Framebuffer->width;
             Column++)
        {
            PutPixel(Framebuffer, Column, Row, Color);
        }
    }
}

static void DrawStatusOS(struct limine_framebuffer *Framebuffer)
{
    uint32_t Background =
        MakePixel(Framebuffer, 18, 16, 20);

    uint32_t StatusRed =
        MakePixel(Framebuffer, 217, 35, 63);

    uint32_t White =
        MakePixel(Framebuffer, 245, 245, 245);

    FillRectangle(
        Framebuffer,
        0,
        0,
        Framebuffer->width,
        Framebuffer->height,
        Background
    );

    FillRectangle(
        Framebuffer,
        0,
        0,
        Framebuffer->width,
        8,
        StatusRed
    );

    uint64_t LogoSize = 96;
    uint64_t LogoX = (Framebuffer->width - LogoSize) / 2;
    uint64_t LogoY = (Framebuffer->height - LogoSize) / 2;

    FillRectangle(
        Framebuffer,
        LogoX,
        LogoY,
        LogoSize,
        LogoSize,
        StatusRed
    );

    FillRectangle(
        Framebuffer,
        LogoX + 12,
        LogoY + 12,
        LogoSize - 24,
        LogoSize - 24,
        Background
    );

    FillRectangle(
        Framebuffer,
        LogoX + 24,
        LogoY + 24,
        48,
        12,
        White
    );

    FillRectangle(
        Framebuffer,
        LogoX + 42,
        LogoY + 24,
        12,
        48,
        White
    );
}

void _start(void)
{
    if (!LIMINE_BASE_REVISION_SUPPORTED(LimineBaseRevision))
        Halt();

    if (FramebufferRequest.response == NULL
        || FramebufferRequest.response->framebuffer_count == 0)
    {
        Halt();
    }

    struct limine_framebuffer *Framebuffer =
        FramebufferRequest.response->framebuffers[0];

    if (Framebuffer->memory_model != LIMINE_FRAMEBUFFER_RGB
        || Framebuffer->bpp != 32
        || Framebuffer->address == NULL)
    {
        Halt();
    }

    DrawStatusOS(Framebuffer);

    Halt();
}
