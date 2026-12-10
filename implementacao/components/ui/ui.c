/*
 * ui_task — laço de 10 ms que:
 *   - redesenha o OLED quando algo muda (perfil, conexão, bateria, senha)
 *   - controla o LED RGB (cor do perfil, pisca anunciando, alertas)
 *   - toca os bipes de conexão, troca de perfil e erro
 *   - apaga tudo quando power pede para dormir
 */
#include "ui.h"

#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "feedback.h"
#include "freertos/task.h"
#include "oled.h"
#include "profiles.h"

static const char *TAG = "ui";

#define TICK_MS          10
#define REFRESH_MS       1000   /* redesenho periódico (bateria) */
#define FLASH_MS         300
#define LABEL_SLOT_PX    32     /* 4 legendas por linha */

static const app_ctx_t *s_ctx;

static const rgb_t s_profile_color[PROFILE_COUNT] = {
    { 0, 40, 0 },    /* Midia:  verde   */
    { 40, 25, 0 },   /* Edicao: amarelo */
    { 35, 0, 35 },   /* Codigo: roxo    */
};
static const rgb_t OFF = { 0, 0, 0 };
static const rgb_t BLUE = { 0, 0, 60 };
static const rgb_t RED = { 80, 0, 0 };

static rgb_t bright(rgb_t c)
{
    rgb_t out = { c.r * 5 > 255 ? 255 : c.r * 5, c.g * 5 > 255 ? 255 : c.g * 5, c.b * 5 > 255 ? 255 : c.b * 5 };
    return out;
}

/* ---------- telas ---------- */

static void draw_label(int x, int row, const char *label)
{
    char buf[LABEL_MAX_CHARS + 1];
    strncpy(buf, label ? label : "", LABEL_MAX_CHARS);
    buf[LABEL_MAX_CHARS] = '\0';
    oled_text(x, row, buf);
}

static void render_main(EventBits_t bits)
{
    const uint8_t idx = profiles_active_index();
    const profile_t *p = profiles_get(idx);
    const char *status = (bits & APP_BIT_BLE_CONNECTED) ? "Conectado"
                         : (bits & APP_BIT_ADVERTISING) ? "Pareando"
                         : "Sem BLE";
    char line[OLED_COLS + 1];

    oled_clear();
    snprintf(line, sizeof(line), "%c:%-7.7s%12.12s", (char)('1' + idx), p->name, status);
    oled_text_inverted_row(0, line);

    const bool tall = OLED_ROWS >= 8;
    const int row_a = tall ? 2 : 1;
    const int row_b = tall ? 4 : 2;
    const int row_enc = tall ? 6 : 3;
    for (int i = 0; i < 4; i++) {
        draw_label(i * LABEL_SLOT_PX, row_a, p->keys[i].label);
        draw_label(i * LABEL_SLOT_PX, row_b, p->keys[i + 4].label);
    }
    if (tall) {
        oled_hline(44);
    }
    oled_text(0, row_enc, p->enc_label);

    if (tall) {
        if (!(bits & APP_BIT_BLE_CONNECTED)) {
            snprintf(line, sizeof(line), "BT: %.17s", CONFIG_DECKMACRO_DEVICE_NAME);
        } else {
#if CONFIG_DECKMACRO_BATTERY_ENABLE
            snprintf(line, sizeof(line), "Bateria %3u%%%s", app_state_battery(),
                     (bits & APP_BIT_LOW_BATTERY) ? " BAIXA" : "");
#else
            snprintf(line, sizeof(line), "Alimentacao USB");
#endif
        }
        oled_text(0, 7, line);
    }
}

static void render_passkey(void)
{
    char digits[8];
    snprintf(digits, sizeof(digits), "%06lu", (unsigned long)app_state_passkey());
    oled_clear();
    oled_text_inverted_row(0, "Pareamento Bluetooth");
    oled_text(0, 2, "Digite no computador:");
    oled_text_2x((OLED_WIDTH - 6 * 12) / 2, OLED_ROWS >= 8 ? 36 : 16, digits);
}

/* ---------- LED ---------- */

static void update_led(EventBits_t bits, uint32_t now_ms, uint32_t *flash_left, rgb_t flash_color)
{
    if (*flash_left > 0) {
        *flash_left = *flash_left > TICK_MS ? *flash_left - TICK_MS : 0;
        led_set(flash_color);
        return;
    }
    if (bits & APP_BIT_PASSKEY) {
        led_set((now_ms / 125) % 2 ? BLUE : OFF);
    } else if (bits & APP_BIT_BLE_CONNECTED) {
        if ((bits & APP_BIT_LOW_BATTERY) && (now_ms % 2000) < 150) {
            led_set(RED);
        } else {
            led_set(s_profile_color[profiles_active_index()]);
        }
    } else if (bits & APP_BIT_ADVERTISING) {
        led_set((now_ms % 1000) < 100 ? BLUE : OFF);
    } else {
        led_set(OFF);
    }
}

/* ---------- sono ---------- */

static void go_dark(void)
{
    if (oled_ok()) {
        oled_clear();
        oled_text(0, OLED_ROWS / 2 - 1, "Dormindo...");
        oled_text(0, OLED_ROWS / 2, "Clique no encoder");
        oled_flush();
        vTaskDelay(pdMS_TO_TICKS(800));
        oled_power(false);
    }
    buzzer_stop();
    led_set(OFF);
    xEventGroupSetBits(s_ctx->events, APP_BIT_UI_OFF);
    vTaskSuspend(NULL);
}

static void ui_task(void *arg)
{
    EventBits_t prev = 0;
    uint32_t now_ms = 0, last_draw_ms = 0;
    uint32_t flash_left = 0;
    rgb_t flash_color = OFF;
    bool dirty = true;

    /* Bipe de inicialização (mesmos tons do exemplo do MacroPad) */
    buzzer_note(988, 80);
    buzzer_note(1319, 120);

    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        const EventBits_t bits = xEventGroupGetBits(s_ctx->events);

        if (bits & APP_BIT_SLEEP_REQUEST) {
            go_dark();
        }

        const EventBits_t changed = bits ^ prev;
        if (changed & (APP_BIT_BLE_CONNECTED | APP_BIT_ADVERTISING | APP_BIT_PASSKEY | APP_BIT_LOW_BATTERY)) {
            dirty = true;
        }
        if ((changed & APP_BIT_BLE_CONNECTED) && (bits & APP_BIT_BLE_CONNECTED)) {
            buzzer_note(988, 80);
            buzzer_note(1319, 120);
        } else if ((changed & APP_BIT_BLE_CONNECTED) && !(bits & APP_BIT_BLE_CONNECTED)) {
            buzzer_note(1319, 80);
            buzzer_note(988, 120);
        }

        if (bits & APP_BIT_PROFILE_CHANGED) {
            xEventGroupClearBits(s_ctx->events, APP_BIT_PROFILE_CHANGED);
            const uint8_t idx = profiles_active_index();
            for (int i = 0; i <= idx; i++) {   /* um bipe por número do perfil */
                buzzer_note(2000, 40);
                buzzer_note(0, 60);
            }
            flash_color = bright(s_profile_color[idx]);
            flash_left = FLASH_MS;
            dirty = true;
        }

        if (bits & APP_BIT_HID_DROPPED) {
            xEventGroupClearBits(s_ctx->events, APP_BIT_HID_DROPPED);
            buzzer_note(400, 100);
            flash_color = RED;
            flash_left = FLASH_MS;
        }

        if (oled_ok() && (dirty || now_ms - last_draw_ms >= REFRESH_MS)) {
            if (bits & APP_BIT_PASSKEY) {
                render_passkey();
            } else {
                render_main(bits);
            }
            oled_flush();
            dirty = false;
            last_draw_ms = now_ms;
        }

        update_led(bits, now_ms, &flash_left, flash_color);
        buzzer_tick(TICK_MS);

        prev = bits & ~(APP_BIT_PROFILE_CHANGED | APP_BIT_HID_DROPPED);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(TICK_MS));
        now_ms += TICK_MS;
    }
}

esp_err_t ui_start(const app_ctx_t *ctx)
{
    s_ctx = ctx;
    esp_err_t err = feedback_init();
    if (err != ESP_OK) {
        return err;
    }
    if (oled_init() != ESP_OK) {
        ESP_LOGW(TAG, "seguindo sem display; confira SDA=21, SCL=22 e o endereço I2C");
    }
    if (xTaskCreatePinnedToCore(ui_task, "ui_task", 4096, NULL,
                                APP_PRIO_UI, NULL, APP_CORE) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
