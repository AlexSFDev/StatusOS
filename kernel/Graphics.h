#ifndef STATUSOS_GRAPHICS_H
#define STATUSOS_GRAPHICS_H

#include <stdint.h>

void GraphicsPutPixel(
    uint64_t X,
    uint64_t Y,
    uint8_t Red,
    uint8_t Green,
    uint8_t Blue
);

void GraphicsFillRectangle(
    uint64_t X,
    uint64_t Y,
    uint64_t Width,
    uint64_t Height,
    uint8_t Red,
    uint8_t Green,
    uint8_t Blue
);

void GraphicsDrawCharacter(char Character, uint64_t X, uint64_t Y);
void GraphicsDrawText(const char *Text, uint64_t X, uint64_t Y);

uint64_t GraphicsGetWidth(void);
uint64_t GraphicsGetHeight(void);

int32_t GraphicsGetMouseX(void);
int32_t GraphicsGetMouseY(void);

#endif
