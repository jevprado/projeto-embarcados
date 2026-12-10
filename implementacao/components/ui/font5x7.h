#pragma once

#include <stdint.h>

#define FONT_FIRST 0x20
#define FONT_LAST  0x7E
#define FONT_WIDTH 5
#define FONT_CELL  6   /* 5 colunas + 1 de espaço */

extern const uint8_t g_font5x7[FONT_LAST - FONT_FIRST + 1][FONT_WIDTH];
