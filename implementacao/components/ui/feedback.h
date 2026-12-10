/* LED RGB (3 canais LEDC) e buzzer passivo (LEDC com frequência variável). */
#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef struct {
    uint8_t r, g, b;
} rgb_t;

esp_err_t feedback_init(void);

void led_set(rgb_t color);

/** Enfileira uma nota (freq_hz = 0 é pausa). Tocada por buzzer_tick(). */
void buzzer_note(uint16_t freq_hz, uint16_t ms);
/** Avança a melodia; chamar a cada `elapsed_ms`. */
void buzzer_tick(uint32_t elapsed_ms);
void buzzer_stop(void);
