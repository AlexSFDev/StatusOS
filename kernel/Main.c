#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../boot/limine.h"
#include "../system/PhysicalMemory.h"
#include "../system/Heap.h"
#include "Graphics.h"

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((volatile uint16_t *)0xB8000)

#define FONT_WIDTH 5
#define FONT_HEIGHT 7
#define CHAR_WIDTH 12
#define CHAR_HEIGHT 18

#define MOUSE_CURSOR_WIDTH  16
#define MOUSE_CURSOR_HEIGHT 16

extern void ShellStart(void);
extern void InterruptsInitialize(void);
extern bool MouseInitialize(void);

extern void InterruptsInitialize(void);
extern void TimerInitialize(void);
extern uint64_t GetSystemTicks(void);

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

static int32_t MouseX;
static int32_t MouseY;
static bool MouseCursorVisible;

static uint32_t MouseCursorSaved[
    MOUSE_CURSOR_WIDTH * MOUSE_CURSOR_HEIGHT
];

static struct limine_framebuffer *ActiveFramebuffer = NULL;

static inline uint64_t IrqSave(void)
{
    uint64_t Flags;
    __asm__ volatile ("pushfq; pop %0; cli" : "=r"(Flags) :: "memory");
    return Flags;
}

static inline void IrqRestore(uint64_t Flags)
{
    if (Flags & (1ull << 9))
        __asm__ volatile ("sti" ::: "memory");
}

static const char FontCharacters[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:;!?+-=/()[]_<>\"@";

static const uint8_t Font[][7] =
{
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16}, {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 18, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31}, {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17}, {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17}, {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31},

    {14, 17, 19, 21, 25, 17, 14},
    {4, 12, 4, 4, 4, 4, 14},
    {14, 17, 1, 2, 4, 8, 31},
    {30, 1, 1, 14, 1, 1, 30},
    {2, 6, 10, 18, 31, 2, 2},
    {31, 16, 16, 30, 1, 1, 30},
    {14, 16, 16, 30, 17, 17, 14},
    {31, 1, 2, 4, 8, 8, 8},
    {14, 17, 17, 14, 17, 17, 14},
    {14, 17, 17, 15, 1, 1, 14},

    {0, 0, 0, 0, 0, 6, 6},
    {0, 0, 0, 0, 0, 4, 8},
    {0, 6, 6, 0, 6, 6, 0},
    {0, 6, 6, 0, 6, 4, 8},
    {4, 4, 4, 4, 4, 0, 4},
    {14, 17, 1, 2, 4, 0, 4},
    {0, 4, 4, 31, 4, 4, 0},
    {0, 0, 0, 31, 0, 0, 0},
    {0, 31, 0, 31, 0, 0, 0},
    {1, 2, 2, 4, 8, 8, 16},
    {2, 4, 8, 8, 8, 4, 2},
    {8, 4, 2, 2, 2, 4, 8},
    {14, 8, 8, 8, 8, 8, 14},
    {14, 2, 2, 2, 2, 2, 14},
    {0, 0, 0, 0, 0, 0, 31},
    {2, 4, 8, 16, 8, 4, 2},
    {8, 4, 2, 1, 2, 4, 8},
    {10, 10, 10, 0, 0, 0, 0},
    {14, 17, 23, 21, 23, 16, 14}
};

static uint16_t MakeCharacter(char Character, uint8_t Color)
{
    return (uint16_t)Character | ((uint16_t)Color << 8);
}

static uint32_t Channel(uint8_t Value, uint8_t MaskSize, uint8_t MaskShift)
{
    uint64_t Maximum = ((uint64_t)1 << MaskSize) - 1;
    return (uint32_t)(((uint64_t)Value * Maximum / 255) << MaskShift);
}

static uint32_t MakePixel(
    struct limine_framebuffer *Framebuffer,
    uint8_t Red,
    uint8_t Green,
    uint8_t Blue)
{
    return Channel(Red, Framebuffer->red_mask_size, Framebuffer->red_mask_shift)
        | Channel(Green, Framebuffer->green_mask_size, Framebuffer->green_mask_shift)
        | Channel(Blue, Framebuffer->blue_mask_size, Framebuffer->blue_mask_shift);
}

static void PutPixel(
    struct limine_framebuffer *Framebuffer,
    uint64_t X,
    uint64_t Y,
    uint32_t Color)
{
    if (X >= Framebuffer->width || Y >= Framebuffer->height)
        return;

    volatile uint32_t *Pixels = (volatile uint32_t *)Framebuffer->address;
    Pixels[Y * (Framebuffer->pitch / 4) + X] = Color;
}

static const uint16_t MouseCursorShape[16] =
{
    0x8000,
    0xC000,
    0xE000,
    0xF000,
    0xF800,
    0xFC00,
    0xFE00,
    0xFF00,
    0xFF80,
    0xFFC0,
    0xFFE0,
    0xFFF0,
    0xFC00,
    0xCC00,
    0x8600,
    0x0300
};

static void MouseCursorHide(void)
{
    if (!MouseCursorVisible || ActiveFramebuffer == NULL)
        return;

    for (uint64_t Y = 0; Y < MOUSE_CURSOR_HEIGHT; Y++)
    {
        for (uint64_t X = 0; X < MOUSE_CURSOR_WIDTH; X++)
        {
            PutPixel(
                ActiveFramebuffer,
                MouseX + X,
                MouseY + Y,
                MouseCursorSaved[
                    Y * MOUSE_CURSOR_WIDTH + X
                ]
            );
        }
    }

    MouseCursorVisible = false;
}

static void MouseCursorDraw(void)
{
    if (ActiveFramebuffer == NULL)
        return;

    volatile uint32_t *Pixels =
        (volatile uint32_t *)ActiveFramebuffer->address;

    uint64_t Pitch = ActiveFramebuffer->pitch / 4;

    uint32_t OutlineColor =
        MakePixel(ActiveFramebuffer, 8, 8, 12);

    uint32_t FillColor =
        MakePixel(ActiveFramebuffer, 250, 250, 250);

    for (uint64_t Y = 0; Y < MOUSE_CURSOR_HEIGHT; Y++)
    {
        for (uint64_t X = 0; X < MOUSE_CURSOR_WIDTH; X++)
        {
            uint64_t ScreenX = MouseX + X;
            uint64_t ScreenY = MouseY + Y;

            if (ScreenX >= ActiveFramebuffer->width ||
                ScreenY >= ActiveFramebuffer->height)
                continue;

            MouseCursorSaved[Y * MOUSE_CURSOR_WIDTH + X] =
                Pixels[ScreenY * Pitch + ScreenX];

            uint16_t Current = MouseCursorShape[Y];

            if (!(Current & (1u << (15 - X))))
                continue;

            uint16_t Left =
                X > 0 ? Current & (1u << (16 - X)) : 0;

            uint16_t Right =
                X < 15 ? Current & (1u << (14 - X)) : 0;

            uint16_t Above =
                Y > 0
                ? MouseCursorShape[Y - 1] & (1u << (15 - X))
                : 0;

            uint16_t Below =
                Y < MOUSE_CURSOR_HEIGHT - 1
                ? MouseCursorShape[Y + 1] & (1u << (15 - X))
                : 0;

            bool Outline = !Left || !Right || !Above || !Below;

            PutPixel(
                ActiveFramebuffer,
                ScreenX,
                ScreenY,
                Outline ? OutlineColor : FillColor
            );
        }
    }

    MouseCursorVisible = true;
}

static bool CursorPixel(int X, int Y, uint32_t *Color)
{
    if (X < 0 || Y < 0 || X >= 16 || Y >= 16)
        return false;

    uint16_t Cur = MouseCursorShape[Y];

    if (!(Cur & (1u << (15 - X))))
        return false;

    bool L = X > 0  && (Cur & (1u << (16 - X)));
    bool R = X < 15 && (Cur & (1u << (14 - X)));
    bool A = Y > 0  && (MouseCursorShape[Y - 1] & (1u << (15 - X)));
    bool B = Y < 15 && (MouseCursorShape[Y + 1] & (1u << (15 - X)));

    *Color = (L && R && A && B)
        ? MakePixel(ActiveFramebuffer, 250, 250, 250)
        : MakePixel(ActiveFramebuffer, 8, 8, 12);

    return true;
}

static void MouseCursorMoveTo(int32_t NX, int32_t NY)
{
    uint32_t NewSaved[MOUSE_CURSOR_WIDTH * MOUSE_CURSOR_HEIGHT];
    volatile uint32_t *Pixels = (volatile uint32_t *)ActiveFramebuffer->address;
    uint64_t Pitch = ActiveFramebuffer->pitch / 4;
    uint32_t C, C2;

    for (int Y = 0; Y < MOUSE_CURSOR_HEIGHT; Y++)
    {
        for (int X = 0; X < MOUSE_CURSOR_WIDTH; X++)
        {
            int SX = NX + X;
            int SY = NY + Y;

            if (SX >= (int)ActiveFramebuffer->width ||
                SY >= (int)ActiveFramebuffer->height)
            {
                NewSaved[Y * MOUSE_CURSOR_WIDTH + X] = 0;
                continue;
            }

            int OX = SX - MouseX;
            int OY = SY - MouseY;

            if (MouseCursorVisible &&
                OX >= 0 && OX < MOUSE_CURSOR_WIDTH &&
                OY >= 0 && OY < MOUSE_CURSOR_HEIGHT)
            {
                NewSaved[Y * MOUSE_CURSOR_WIDTH + X] =
                    MouseCursorSaved[OY * MOUSE_CURSOR_WIDTH + OX];
            }
            else
            {
                NewSaved[Y * MOUSE_CURSOR_WIDTH + X] =
                    Pixels[(uint64_t)SY * Pitch + SX];
            }
        }
    }

    if (MouseCursorVisible)
    {
        for (int Y = 0; Y < MOUSE_CURSOR_HEIGHT; Y++)
        {
            for (int X = 0; X < MOUSE_CURSOR_WIDTH; X++)
            {
                if (!CursorPixel(X, Y, &C))
                    continue;

                int SX = MouseX + X;
                int SY = MouseY + Y;

                if (CursorPixel(SX - NX, SY - NY, &C2))
                    continue;

                PutPixel(
                    ActiveFramebuffer,
                    SX,
                    SY,
                    MouseCursorSaved[Y * MOUSE_CURSOR_WIDTH + X]
                );
            }
        }
    }

    for (int Y = 0; Y < MOUSE_CURSOR_HEIGHT; Y++)
    {
        for (int X = 0; X < MOUSE_CURSOR_WIDTH; X++)
        {
            if (CursorPixel(X, Y, &C))
                PutPixel(ActiveFramebuffer, NX + X, NY + Y, C);
        }
    }

    for (int I = 0; I < MOUSE_CURSOR_WIDTH * MOUSE_CURSOR_HEIGHT; I++)
        MouseCursorSaved[I] = NewSaved[I];

    MouseX = NX;
    MouseY = NY;
    MouseCursorVisible = true;
}

void MouseMove(int32_t X, int32_t Y)
{
    if (ActiveFramebuffer == NULL)
        return;

    if (X == 0 && Y == 0)
        return;

    int32_t NewX = MouseX + X;
    int32_t NewY = MouseY + Y;

    if (NewX < 0)
        NewX = 0;

    if (NewY < 0)
        NewY = 0;

    if (NewX >= (int32_t)ActiveFramebuffer->width)
        NewX = ActiveFramebuffer->width - 1;

    if (NewY >= (int32_t)ActiveFramebuffer->height)
        NewY = ActiveFramebuffer->height - 1;

    if (NewX == MouseX && NewY == MouseY)
        return;

    MouseCursorMoveTo(NewX, NewY);
}

static void MouseCursorStart(void)
{
    MouseX = ActiveFramebuffer->width / 2;
    MouseY = ActiveFramebuffer->height / 2;

    MouseCursorDraw();
}

static void FillRectangle(
    struct limine_framebuffer *Framebuffer,
    uint64_t X,
    uint64_t Y,
    uint64_t Width,
    uint64_t Height,
    uint32_t Color)
{
    for (uint64_t Row = Y; Row < Y + Height && Row < Framebuffer->height; Row++)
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
    uint32_t Background = MakePixel(Framebuffer, 18, 16, 20);
    uint32_t StatusRed = MakePixel(Framebuffer, 217, 35, 63);
    uint32_t White = MakePixel(Framebuffer, 245, 245, 245);

    FillRectangle(Framebuffer, 0, 0, Framebuffer->width,
                  Framebuffer->height, Background);
    FillRectangle(Framebuffer, 0, 0, Framebuffer->width, 8, StatusRed);

    uint64_t LogoSize = 96;
    uint64_t LogoX = (Framebuffer->width - LogoSize) / 2;
    uint64_t LogoY = (Framebuffer->height - LogoSize) / 2;

    FillRectangle(Framebuffer, LogoX, LogoY, LogoSize, LogoSize, StatusRed);
    FillRectangle(Framebuffer, LogoX + 12, LogoY + 12,
                  LogoSize - 24, LogoSize - 24, Background);
    FillRectangle(Framebuffer, LogoX + 24, LogoY + 24, 48, 12, White);
    FillRectangle(Framebuffer, LogoX + 42, LogoY + 24, 12, 48, White);
}

static void DrawGlyph(char Character, size_t X, size_t Y)
{
    if (Character >= 'a' && Character <= 'z')
        Character -= 'a' - 'A';

    for (size_t Index = 0; Index < sizeof(FontCharacters) - 1; Index++)
    {
        if (FontCharacters[Index] != Character)
            continue;

        uint32_t Foreground = MakePixel(ActiveFramebuffer, 245, 245, 245);
        uint32_t Background = MakePixel(ActiveFramebuffer, 18, 16, 20);

        for (size_t Row = 0; Row < FONT_HEIGHT; Row++)
        {
            for (size_t Column = 0; Column < FONT_WIDTH; Column++)
            {
                uint32_t Color =
                    (Font[Index][Row] & (1 << (FONT_WIDTH - 1 - Column)))
                    ? Foreground : Background;

                for (size_t ScaleY = 0; ScaleY < 2; ScaleY++)
                {
                    for (size_t ScaleX = 0; ScaleX < 2; ScaleX++)
                    {
                        PutPixel(
                            ActiveFramebuffer,
                            X + Column * 2 + ScaleX,
                            Y + Row * 2 + ScaleY,
                            Color
                        );
                    }
                }
            }
        }

        return;
    }
}

void GraphicsPutPixel(
    uint64_t X,
    uint64_t Y,
    uint8_t Red,
    uint8_t Green,
    uint8_t Blue)
{
    if (ActiveFramebuffer == NULL)
        return;

    uint64_t IrqFlags = IrqSave();

    MouseCursorHide();

    PutPixel(
        ActiveFramebuffer,
        X,
        Y,
        MakePixel(ActiveFramebuffer, Red, Green, Blue)
    );

    MouseCursorDraw();

    IrqRestore(IrqFlags);
}

void GraphicsFillRectangle(
    uint64_t X,
    uint64_t Y,
    uint64_t Width,
    uint64_t Height,
    uint8_t Red,
    uint8_t Green,
    uint8_t Blue)
{
    if (ActiveFramebuffer == NULL)
        return;

    uint64_t IrqFlags = IrqSave();

    MouseCursorHide();

    FillRectangle(
        ActiveFramebuffer,
        X,
        Y,
        Width,
        Height,
        MakePixel(ActiveFramebuffer, Red, Green, Blue)
    );

    MouseCursorDraw();

    IrqRestore(IrqFlags);
}

void GraphicsDrawCharacter(char Character, uint64_t X, uint64_t Y)
{
    if (ActiveFramebuffer == NULL)
        return;

    uint64_t IrqFlags = IrqSave();

    MouseCursorHide();

    DrawGlyph(Character, X, Y);

    MouseCursorDraw();

    IrqRestore(IrqFlags);
}

void GraphicsDrawText(const char *Text, uint64_t X, uint64_t Y)
{
    if (ActiveFramebuffer == NULL || Text == NULL)
        return;

    uint64_t IrqFlags = IrqSave();

    MouseCursorHide();

    while (*Text)
    {
        DrawGlyph(*Text++, X, Y);
        X += CHAR_WIDTH;
    }

    MouseCursorDraw();

    IrqRestore(IrqFlags);
}

uint64_t GraphicsGetWidth(void)
{
    return ActiveFramebuffer != NULL
        ? ActiveFramebuffer->width : 0;
}

uint64_t GraphicsGetHeight(void)
{
    return ActiveFramebuffer != NULL
        ? ActiveFramebuffer->height : 0;
}

int32_t GraphicsGetMouseX(void)
{
    return MouseX;
}

int32_t GraphicsGetMouseY(void)
{
    return MouseY;
}

static void ScrollFramebuffer(void)
{
    uint64_t ScrollPixels = CHAR_HEIGHT;
    uint64_t Width = ActiveFramebuffer->width;
    uint64_t Height = ActiveFramebuffer->height;
    volatile uint32_t *Pixels = (volatile uint32_t *)ActiveFramebuffer->address;
    uint64_t Pitch = ActiveFramebuffer->pitch / 4;

    for (uint64_t Y = ScrollPixels; Y < Height; Y++)
    {
        for (uint64_t X = 0; X < Width; X++)
        {
            Pixels[(Y - ScrollPixels) * Pitch + X] =
                Pixels[Y * Pitch + X];
        }
    }

    FillRectangle(
        ActiveFramebuffer,
        0,
        Height - ScrollPixels,
        Width,
        ScrollPixels,
        MakePixel(ActiveFramebuffer, 18, 16, 20)
    );

    CursorY = Height / CHAR_HEIGHT - 1;
}

static void FramebufferPutCharacter(char Character)
{
    MouseCursorHide();

    size_t Columns = ActiveFramebuffer->width / CHAR_WIDTH;
    size_t Rows = ActiveFramebuffer->height / CHAR_HEIGHT;

    if (Character == '\n')
    {
        CursorX = 0;
        CursorY++;

        if (CursorY >= Rows)
            ScrollFramebuffer();

        MouseCursorDraw();
        return;
    }

    if (Character == '\b')
    {
        if (CursorX > 0)
            CursorX--;
        else if (CursorY > 0)
        {
            CursorY--;
            CursorX = Columns - 1;
        }

        FillRectangle(
            ActiveFramebuffer,
            CursorX * CHAR_WIDTH,
            CursorY * CHAR_HEIGHT,
            CHAR_WIDTH,
            CHAR_HEIGHT,
            MakePixel(ActiveFramebuffer, 18, 16, 20)
        );

        MouseCursorDraw();
        return;
    }

    DrawGlyph(Character, CursorX * CHAR_WIDTH, CursorY * CHAR_HEIGHT);
    CursorX++;

    if (CursorX >= Columns)
    {
        CursorX = 0;
        CursorY++;
    }

    if (CursorY >= Rows)
        ScrollFramebuffer();

    MouseCursorDraw();
}

void ClearScreen(void)
{
    if (ActiveFramebuffer != NULL)
    {
        uint64_t IrqFlags = IrqSave();

        MouseCursorHide();

        FillRectangle(
            ActiveFramebuffer,
            0,
            0,
            ActiveFramebuffer->width,
            ActiveFramebuffer->height,
            MakePixel(ActiveFramebuffer, 18, 16, 20)
        );

        FillRectangle(
            ActiveFramebuffer,
            0,
            0,
            ActiveFramebuffer->width,
            6,
            MakePixel(ActiveFramebuffer, 217, 35, 63)
        );

        CursorX = 0;
        CursorY = 1;

        MouseCursorDraw();

        IrqRestore(IrqFlags);

        return;
    }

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
    if (ActiveFramebuffer != NULL)
    {
        uint64_t IrqFlags = IrqSave();
        FramebufferPutCharacter(Character);
        IrqRestore(IrqFlags);
        return;
    }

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
        CursorY = 0;
}

void Print(const char *Text)
{
    while (*Text)
        PutCharacter(*Text++);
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

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request MemoryMapRequest =
{
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request HHDMRequest =
{
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

static void Halt(void)
{
    for (;;)
        __asm__ volatile ("cli; hlt");
}

void _start(void)
{
    uint64_t Cr0;
    uint64_t Cr4;

    __asm__ volatile ("mov %%cr0, %0" : "=r"(Cr0));

    Cr0 &= ~((uint64_t)1 << 2);
    Cr0 &= ~((uint64_t)1 << 3);
    Cr0 |=  ((uint64_t)1 << 1);

    __asm__ volatile ("mov %0, %%cr0" :: "r"(Cr0) : "memory");

    __asm__ volatile ("mov %%cr4, %0" : "=r"(Cr4));

    Cr4 |= ((uint64_t)1 << 9);
    Cr4 |= ((uint64_t)1 << 10);

    __asm__ volatile ("mov %0, %%cr4" :: "r"(Cr4) : "memory");

    if (!LIMINE_BASE_REVISION_SUPPORTED(LimineBaseRevision))
        Halt();

    if (FramebufferRequest.response == NULL
        || FramebufferRequest.response->framebuffer_count == 0)
        Halt();

    struct limine_framebuffer *Framebuffer =
        FramebufferRequest.response->framebuffers[0];

    if (Framebuffer->memory_model != LIMINE_FRAMEBUFFER_RGB
        || Framebuffer->bpp != 32
        || Framebuffer->address == NULL)
        Halt();

    if (MemoryMapRequest.response == NULL ||
        HHDMRequest.response == NULL)
    {
        Halt();
    }

    if (!PMMInitialize(
            MemoryMapRequest.response,
            HHDMRequest.response->offset))
    {
        Halt();
    }

    if (!HeapInitialize())
    {
        Halt();
    }

    void *HeapTest = HeapAllocate(128);

    if (HeapTest == NULL)
    {
        Halt();
    }

    uint8_t *TestMemory = (uint8_t *)HeapTest;

    TestMemory[0] = 0x53;
    TestMemory[127] = 0x4F;

    if (TestMemory[0] != 0x53 ||
        TestMemory[127] != 0x4F)
    {
        Halt();
    }

    if (!HeapFree(HeapTest))
    {
        Halt();
    }

    DrawStatusOS(Framebuffer);

    ActiveFramebuffer = Framebuffer;
    ClearScreen();

    InterruptsInitialize();

    ScreenColorValue = COLOR_WHITE;
    PrintLine("STATUSOS 0.2.0");
    PrintLine("Framebuffer console ready.");
    PrintLine("");

    if (MouseInitialize())
    {
        MouseCursorStart();
        PrintLine("PS/2 MOUSE READY.");
    }
    else
    {
        PrintLine("PS/2 mouse unavailable.");
    }

    TimerInitialize();

    GraphicsDrawText("GRAPHICS API READY", 50, 70);

    ShellStart();
    Halt();
}
