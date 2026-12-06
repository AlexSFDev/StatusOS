#include <stdint.h>
#include <stddef.h>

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
