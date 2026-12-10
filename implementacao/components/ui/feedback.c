#include "feedback.h"

#include "board_pins.h"
#include "driver/ledc.h"
#include "esp_check.h"

static const char *TAG = "feedback";

#define LED_TIMER      LEDC_TIMER_0
#define LED_FREQ_HZ    5000
#define LED_RES        LEDC_TIMER_8_BIT
#define BUZ_TIMER      LEDC_TIMER_1
#define BUZ_RES        LEDC_TIMER_10_BIT
#define BUZ_DUTY_ON    512            /* 50 % em 10 bits */
#define BUZ_CHANNEL    LEDC_CHANNEL_3
#define MODE           LEDC_LOW_SPEED_MODE
#define NOTE_QUEUE_LEN 12

static const ledc_channel_t s_led_ch[3] = { LEDC_CHANNEL_0, LEDC_CHANNEL_1, LEDC_CHANNEL_2 };
static const gpio_num_t s_led_pin[3] = { PIN_LED_R, PIN_LED_G, PIN_LED_B };

typedef struct {
    uint16_t freq;
    uint16_t ms;
} note_t;

static note_t s_notes[NOTE_QUEUE_LEN];
static int s_head, s_count;
static uint32_t s_note_left_ms;
static bool s_playing;

static uint32_t led_duty(uint8_t v)
{
#if CONFIG_DECKMACRO_LED_COMMON_ANODE
    return 255 - v;
#else
    return v;
#endif
}

esp_err_t feedback_init(void)
{
    const ledc_timer_config_t led_timer = {
        .speed_mode = MODE,
        .timer_num = LED_TIMER,
        .duty_resolution = LED_RES,
        .freq_hz = LED_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&led_timer), TAG, "timer LED");
    for (int i = 0; i < 3; i++) {
        const ledc_channel_config_t ch = {
            .gpio_num = s_led_pin[i],
            .speed_mode = MODE,
            .channel = s_led_ch[i],
            .timer_sel = LED_TIMER,
            .duty = led_duty(0),
            .hpoint = 0,
        };
        ESP_RETURN_ON_ERROR(ledc_channel_config(&ch), TAG, "canal LED %d", i);
    }

    const ledc_timer_config_t buz_timer = {
        .speed_mode = MODE,
        .timer_num = BUZ_TIMER,
        .duty_resolution = BUZ_RES,
        .freq_hz = 2000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&buz_timer), TAG, "timer buzzer");
    const ledc_channel_config_t buz = {
        .gpio_num = PIN_BUZZER,
        .speed_mode = MODE,
        .channel = BUZ_CHANNEL,
        .timer_sel = BUZ_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_RETURN_ON_ERROR(ledc_channel_config(&buz), TAG, "canal buzzer");
    return ESP_OK;
}

void led_set(rgb_t c)
{
    const uint8_t v[3] = { c.r, c.g, c.b };
    for (int i = 0; i < 3; i++) {
        ledc_set_duty(MODE, s_led_ch[i], led_duty(v[i]));
        ledc_update_duty(MODE, s_led_ch[i]);
    }
}

static void tone(uint16_t freq)
{
    if (freq == 0) {
        ledc_set_duty(MODE, BUZ_CHANNEL, 0);
    } else {
        ledc_set_freq(MODE, BUZ_TIMER, freq);
        ledc_set_duty(MODE, BUZ_CHANNEL, BUZ_DUTY_ON);
    }
    ledc_update_duty(MODE, BUZ_CHANNEL);
}

void buzzer_note(uint16_t freq_hz, uint16_t ms)
{
#if CONFIG_DECKMACRO_BUZZER_ENABLE
    if (s_count == NOTE_QUEUE_LEN) {
        return;
    }
    s_notes[(s_head + s_count) % NOTE_QUEUE_LEN] = (note_t){ freq_hz, ms };
    s_count++;
#endif
}

void buzzer_tick(uint32_t elapsed_ms)
{
    if (s_playing) {
        if (s_note_left_ms > elapsed_ms) {
            s_note_left_ms -= elapsed_ms;
            return;
        }
        s_playing = false;
    }
    if (s_count == 0) {
        tone(0);
        return;
    }
    const note_t n = s_notes[s_head];
    s_head = (s_head + 1) % NOTE_QUEUE_LEN;
    s_count--;
    tone(n.freq);
    s_note_left_ms = n.ms;
    s_playing = true;
}

void buzzer_stop(void)
{
    s_count = 0;
    s_playing = false;
    tone(0);
}
