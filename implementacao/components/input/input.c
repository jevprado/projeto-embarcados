/*
 * input_task — varredura a cada 1 ms.
 *   - 8 teclas + botão do encoder: debounce por integração (estado estável por 5 ms)
 *   - giro do encoder: periférico PCNT em quadratura, com filtro de glitch
 */
#include "input.h"

#include "board_pins.h"
#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/task.h"

static const char *TAG = "input";

#define SCAN_PERIOD_MS   1
#define DEBOUNCE_MS      5
#define ENC_BUTTON_INDEX APP_KEY_COUNT        /* 9ª entrada do vetor de debounce */
#define BUTTON_COUNT     (APP_KEY_COUNT + 1)
#define PCNT_LIMIT       1000

static const gpio_num_t s_button_pins[BUTTON_COUNT] = {
    PIN_KEY_1, PIN_KEY_2, PIN_KEY_3, PIN_KEY_4,
    PIN_KEY_5, PIN_KEY_6, PIN_KEY_7, PIN_KEY_8,
    PIN_ENC_SW,
};

typedef struct {
    bool pressed;     /* estado estável */
    uint8_t counter;  /* ms consecutivos com leitura diferente do estado estável */
} debounce_t;

static const app_ctx_t *s_ctx;
static pcnt_unit_handle_t s_pcnt;
static debounce_t s_buttons[BUTTON_COUNT];

static esp_err_t buttons_init(void)
{
    uint64_t mask = 0;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        mask |= 1ULL << s_button_pins[i];
    }
    const gpio_config_t cfg = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&cfg), TAG, "gpio_config");

    /* Começa com o estado real: uma tecla já pressionada no boot (por exemplo o
     * botão do encoder que acordou o chip) não gera evento de "pressionar". */
    for (int i = 0; i < BUTTON_COUNT; i++) {
        s_buttons[i].pressed = gpio_get_level(s_button_pins[i]) == 0;
        s_buttons[i].counter = 0;
    }
    return ESP_OK;
}

static esp_err_t encoder_init(void)
{
    const pcnt_unit_config_t unit_cfg = {
        .low_limit = -PCNT_LIMIT,
        .high_limit = PCNT_LIMIT,
        .flags.accum_count = true,   /* não perde pulsos quando o contador atinge o limite */
    };
    ESP_RETURN_ON_ERROR(pcnt_new_unit(&unit_cfg, &s_pcnt), TAG, "pcnt_new_unit");

    const pcnt_glitch_filter_config_t filter = { .max_glitch_ns = 10000 };
    ESP_RETURN_ON_ERROR(pcnt_unit_set_glitch_filter(s_pcnt, &filter), TAG, "glitch filter");

    pcnt_channel_handle_t chan_a, chan_b;
    const pcnt_chan_config_t a_cfg = { .edge_gpio_num = PIN_ENC_A, .level_gpio_num = PIN_ENC_B };
    const pcnt_chan_config_t b_cfg = { .edge_gpio_num = PIN_ENC_B, .level_gpio_num = PIN_ENC_A };
    ESP_RETURN_ON_ERROR(pcnt_new_channel(s_pcnt, &a_cfg, &chan_a), TAG, "chan a");
    ESP_RETURN_ON_ERROR(pcnt_new_channel(s_pcnt, &b_cfg, &chan_b), TAG, "chan b");

    /* Decodificação x4 da quadratura */
    pcnt_channel_set_edge_action(chan_a, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_level_action(chan_a, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    pcnt_channel_set_edge_action(chan_b, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);
    pcnt_channel_set_level_action(chan_b, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE);

    ESP_RETURN_ON_ERROR(pcnt_unit_add_watch_point(s_pcnt, -PCNT_LIMIT), TAG, "watch low");
    ESP_RETURN_ON_ERROR(pcnt_unit_add_watch_point(s_pcnt, PCNT_LIMIT), TAG, "watch high");

    /* O KY-040 já tem pull-up de 10 kΩ em CLK/DT; o interno ajuda em módulos sem ele */
    gpio_pullup_en(PIN_ENC_A);
    gpio_pullup_en(PIN_ENC_B);

    ESP_RETURN_ON_ERROR(pcnt_unit_enable(s_pcnt), TAG, "enable");
    ESP_RETURN_ON_ERROR(pcnt_unit_clear_count(s_pcnt), TAG, "clear");
    ESP_RETURN_ON_ERROR(pcnt_unit_start(s_pcnt), TAG, "start");
    return ESP_OK;
}

static void publish(input_event_type_t type, uint8_t key)
{
    const input_event_t ev = { .type = type, .key = key };
    if (xQueueSend(s_ctx->q_events, &ev, 0) != pdTRUE) {
        ESP_LOGW(TAG, "q_events cheia, evento %d descartado", type);
    }
    xEventGroupSetBits(s_ctx->events, APP_BIT_ACTIVITY);
}

static void scan_buttons(void)
{
    for (int i = 0; i < BUTTON_COUNT; i++) {
        debounce_t *b = &s_buttons[i];
        const bool raw = gpio_get_level(s_button_pins[i]) == 0;
        if (raw == b->pressed) {
            b->counter = 0;
            continue;
        }
        if (++b->counter < DEBOUNCE_MS / SCAN_PERIOD_MS) {
            continue;
        }
        b->pressed = raw;
        b->counter = 0;
        if (i == ENC_BUTTON_INDEX) {
            publish(raw ? INPUT_EV_ENC_DOWN : INPUT_EV_ENC_UP, 0);
        } else {
            publish(raw ? INPUT_EV_KEY_DOWN : INPUT_EV_KEY_UP, (uint8_t)i);
        }
    }
}

static void scan_encoder(int *last_count)
{
    int count = 0;
    if (pcnt_unit_get_count(s_pcnt, &count) != ESP_OK) {
        return;
    }
    const int per_detent = CONFIG_DECKMACRO_ENCODER_COUNTS_PER_DETENT;
    int delta = count - *last_count;
    while (delta >= per_detent || delta <= -per_detent) {
        bool cw = delta > 0;
#if CONFIG_DECKMACRO_ENCODER_INVERT
        cw = !cw;
#endif
        publish(cw ? INPUT_EV_ENC_CW : INPUT_EV_ENC_CCW, 0);
        const int step = delta > 0 ? per_detent : -per_detent;
        *last_count += step;
        delta -= step;
    }
}

static void input_task(void *arg)
{
    int last_count = 0;
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        scan_buttons();
        scan_encoder(&last_count);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(SCAN_PERIOD_MS));
    }
}

esp_err_t input_start(const app_ctx_t *ctx)
{
    s_ctx = ctx;
    ESP_RETURN_ON_ERROR(buttons_init(), TAG, "botões");
    ESP_RETURN_ON_ERROR(encoder_init(), TAG, "encoder");
    if (xTaskCreatePinnedToCore(input_task, "input_task", 3072, NULL,
                                APP_PRIO_INPUT, NULL, APP_CORE) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "input_task iniciada (varredura de %d ms, debounce de %d ms)", SCAN_PERIOD_MS, DEBOUNCE_MS);
    return ESP_OK;
}
