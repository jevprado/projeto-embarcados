/* OLED SSD1306 via I2C (esp_lcd) com framebuffer local de 1 bit por pixel. */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#define OLED_WIDTH  128
#define OLED_HEIGHT CONFIG_DECKMACRO_OLED_HEIGHT
#define OLED_ROWS   (OLED_HEIGHT / 8)   /* linhas de texto (páginas de 8 px) */
#define OLED_COLS   (OLED_WIDTH / 6)    /* 21 caracteres por linha */

esp_err_t oled_init(void);
bool oled_ok(void);

void oled_clear(void);
/** Texto na linha `row` (0..OLED_ROWS-1), começando no pixel x. */
void oled_text(int x, int row, const char *s);
/** Linha inteira em vídeo invertido (barra clara com texto escuro). */
void oled_text_inverted_row(int row, const char *s);
/** Texto ampliado 2x a partir do pixel (x, y). */
void oled_text_2x(int x, int y, const char *s);
void oled_hline(int y);

esp_err_t oled_flush(void);
esp_err_t oled_power(bool on);
