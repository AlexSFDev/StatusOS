#include <stdint.h>
#include <stdbool.h>
#include "../kernel/Graphics.h"
#include "Desktop.h"

extern uint64_t GraphicsGetWidth(void);
extern uint64_t GraphicsGetHeight(void);

extern int32_t GraphicsGetMouseX(void);
extern int32_t GraphicsGetMouseY(void);
extern uint8_t MouseGetButtons(void);

extern char KeyboardReadCharacter(void);

#define COLOR_BG_R  24
#define COLOR_BG_G  27
#define COLOR_BG_B  33

#define COLOR_PANEL_R  32
#define COLOR_PANEL_G  36
#define COLOR_PANEL_B  44

#define COLOR_RED_R  217
#define COLOR_RED_G  35
#define COLOR_RED_B  63

#define COLOR_WHITE_R  240
#define COLOR_WHITE_G  242
#define COLOR_WHITE_B  246

static bool StartMenuOpen = false;
static uint8_t PreviousButtons = 0;

static void Fill(
    uint64_t X,
    uint64_t Y,
    uint64_t Width,
    uint64_t Height,
    uint8_t R,
    uint8_t G,
    uint8_t B)
{
    GraphicsFillRectangle(X, Y, Width, Height, R, G, B);
}

static void Text(const char *Value, uint64_t X, uint64_t Y)
{
    GraphicsDrawText(Value, X, Y);
}

static void DrawDesktop(void)
{
    uint64_t Width = GraphicsGetWidth();
    uint64_t Height = GraphicsGetHeight();

    Fill(0, 0, Width, Height,
         COLOR_BG_R, COLOR_BG_G, COLOR_BG_B);

    Fill(0, 0, Width, 5,
         COLOR_RED_R, COLOR_RED_G, COLOR_RED_B);

    Fill(0, 5, Width, 34,
         COLOR_PANEL_R, COLOR_PANEL_G, COLOR_PANEL_B);

    Text("STATUSOS 0.2.0", 18, 17);
    Text("DESKTOP", Width - 110, 17);

    Fill(28, 70, 48, 48,
         COLOR_PANEL_R, COLOR_PANEL_G, COLOR_PANEL_B);
    Fill(38, 80, 28, 28,
         COLOR_RED_R, COLOR_RED_G, COLOR_RED_B);
    Text("FILES", 28, 130);

    Fill(28, 165, 48, 48,
         COLOR_PANEL_R, COLOR_PANEL_G, COLOR_PANEL_B);
    Fill(38, 175, 28, 28,
         90, 120, 180);
    Text("TERMINAL", 28, 225);

    Fill(0, Height - 48, Width, 48,
         COLOR_PANEL_R, COLOR_PANEL_G, COLOR_PANEL_B);

    Fill(12, Height - 38, 32, 28,
         COLOR_RED_R, COLOR_RED_G, COLOR_RED_B);

    Text("S", 23, Height - 29);
    Text("STATUSOS", 58, Height - 29);

    Text("0.2.0", Width - 70, Height - 29);

    if (StartMenuOpen)
    {
        uint64_t MenuY = Height - 48 - 270;

        Fill(12, MenuY, 300, 260,
             COLOR_PANEL_R, COLOR_PANEL_G, COLOR_PANEL_B);

        Fill(12, MenuY, 300, 4,
             COLOR_RED_R, COLOR_RED_G, COLOR_RED_B);

        Text("STATUSOS", 30, MenuY + 22);
        Text("APPLICATIONS", 30, MenuY + 58);

        Fill(28, MenuY + 82, 260, 42,
             45, 50, 60);
        Text("TERMINAL", 42, MenuY + 98);

        Fill(28, MenuY + 132, 260, 42,
             45, 50, 60);
        Text("FILES", 42, MenuY + 148);

        Fill(28, MenuY + 182, 260, 42,
             45, 50, 60);
        Text("SETTINGS", 42, MenuY + 198);
    }
}

static void HandleMouseClick(void)
{
    uint8_t Buttons = MouseGetButtons();

    bool LeftPressed =
        (Buttons & 1) && !(PreviousButtons & 1);

    PreviousButtons = Buttons;

    if (!LeftPressed)
        return;

    int32_t X = GraphicsGetMouseX();
    int32_t Y = GraphicsGetMouseY();

    uint64_t Width = GraphicsGetWidth();
    uint64_t Height = GraphicsGetHeight();

    if (Y >= (int32_t)(Height - 48) &&
        X >= 12 && X <= 44)
    {
        StartMenuOpen = !StartMenuOpen;
        DrawDesktop();
        return;
    }

    if (StartMenuOpen)
    {
        uint64_t MenuY = Height - 48 - 270;

        if (Y >= (int32_t)(MenuY + 82) &&
            Y <= (int32_t)(MenuY + 224) &&
            X >= 28 && X <= 288)
        {
            StartMenuOpen = false;
            DrawDesktop();
        }
    }

    (void)Width;
}

void DesktopStart(void)
{
    StartMenuOpen = false;
    PreviousButtons = MouseGetButtons();

    DrawDesktop();

    for (;;)
    {
        char Character = KeyboardReadCharacter();

        if (Character == 27)
            break;

        HandleMouseClick();
    }
}
