/*
 * logic_task — traduz eventos de entrada em relatórios HID conforme o perfil ativo.
 * Não conhece Bluetooth: só publica hid_report_t em q_hid.
 */
#include "profiles.h"

#include <string.h>
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "hid_codes.h"
#include "nvs.h"

static const char *TAG = "profiles";

#define NVS_NAMESPACE   "deckmacro"
#define NVS_KEY_PROFILE "profile"
#define MACRO_REPORT_GAP_MS 10     /* folga entre relatórios de macro para não encher a pilha BLE */
#define ENC_SLOT        APP_KEY_COUNT
#define SLOT_COUNT      (APP_KEY_COUNT + 1)
#define KBD_MAX_KEYS    6

static const app_ctx_t *s_ctx;
static uint8_t s_active;

/* Ação capturada no momento em que cada botão foi pressionado. Assim o "soltar"
 * libera a mesma tecla mesmo que o perfil tenha mudado no meio. */
static const action_t *s_held[SLOT_COUNT];
static uint16_t s_consumer_down;

uint8_t profiles_active_index(void)
{
    return s_active;
}

const profile_t *profiles_get(uint8_t index)
{
    return &g_profiles[index % PROFILE_COUNT];
}

/* ---------- envio ---------- */

static void push(const hid_report_t *r, bool paced)
{
    xQueueSend(s_ctx->q_hid, r, portMAX_DELAY);
    if (paced) {
        vTaskDelay(pdMS_TO_TICKS(MACRO_REPORT_GAP_MS));
    }
}

/* Relatório de teclado = todas as ACT_KEY seguradas + uma tecla extra opcional */
static void send_keyboard(uint8_t extra_mod, uint8_t extra_key, bool paced)
{
    hid_report_t r = { .report_id = HID_REPORT_ID_KEYBOARD, .len = 8 };
    int n = 0;
    r.data[0] = extra_mod;
    if (extra_key) {
        r.data[2 + n++] = extra_key;
    }
    for (int i = 0; i < SLOT_COUNT; i++) {
        const action_t *a = s_held[i];
        if (!a || a->type != ACT_KEY) {
            continue;
        }
        r.data[0] |= a->mod;
        if (a->key && n < KBD_MAX_KEYS && memchr(&r.data[2], a->key, n) == NULL) {
            r.data[2 + n++] = a->key;
        }
    }
    push(&r, paced);
}

static void send_consumer(uint16_t usage)
{
    hid_report_t r = { .report_id = HID_REPORT_ID_CONSUMER, .len = 2 };
    r.data[0] = usage & 0xFF;
    r.data[1] = usage >> 8;
    push(&r, false);
}

static void tap_key(uint8_t mod, uint8_t key, bool paced)
{
    send_keyboard(mod, key, paced);
    send_keyboard(0, 0, paced);
}

/* ---------- macros ---------- */

static bool ascii_to_hid(char c, uint8_t *mod, uint8_t *key)
{
    *mod = 0;
    if (c >= 'a' && c <= 'z') {
        *key = KEY_A + (c - 'a');
    } else if (c >= 'A' && c <= 'Z') {
        *key = KEY_A + (c - 'A');
        *mod = MOD_LSHIFT;
    } else if (c >= '1' && c <= '9') {
        *key = KEY_1 + (c - '1');
    } else if (c == '0') {
        *key = KEY_0;
    } else if (c == ' ') {
        *key = KEY_SPACE;
    } else if (c == '\n') {
        *key = KEY_ENTER;
    } else if (c == '\t') {
        *key = KEY_TAB;
    } else if (c == '-') {
        *key = KEY_MINUS;
    } else {
        return false;
    }
    return true;
}

static void run_macro(const macro_t *m)
{
    for (int i = 0; i < m->count; i++) {
        const macro_step_t *s = &m->steps[i];
        switch (s->type) {
        case STEP_KEY:
            tap_key(s->mod, s->key, true);
            break;
        case STEP_TEXT:
            for (const char *c = s->text; *c; c++) {
                uint8_t mod, key;
                if (ascii_to_hid(*c, &mod, &key)) {
                    tap_key(mod, key, true);
                } else {
                    ESP_LOGW(TAG, "caractere '%c' não suportado na macro", *c);
                }
            }
            break;
        case STEP_DELAY:
            vTaskDelay(pdMS_TO_TICKS(s->delay_ms));
            break;
        }
    }
}

/* ---------- perfis ---------- */

static void release_all(void)
{
    memset(s_held, 0, sizeof(s_held));
    send_keyboard(0, 0, false);
    if (s_consumer_down) {
        s_consumer_down = 0;
        send_consumer(0);
    }
}

static void save_profile(uint8_t index)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    nvs_set_u8(h, NVS_KEY_PROFILE, index);
    nvs_commit(h);
    nvs_close(h);
}

static uint8_t load_profile(void)
{
    nvs_handle_t h;
    uint8_t index = 0;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u8(h, NVS_KEY_PROFILE, &index);
        nvs_close(h);
    }
    return index < PROFILE_COUNT ? index : 0;
}

static void next_profile(void)
{
    release_all();
    s_active = (s_active + 1) % PROFILE_COUNT;
    save_profile(s_active);
    xEventGroupSetBits(s_ctx->events, APP_BIT_PROFILE_CHANGED);
    ESP_LOGI(TAG, "perfil %u: %s", s_active + 1, g_profiles[s_active].name);
}

/* ---------- pressionar / soltar / toque ---------- */

static void press(int slot, const action_t *a)
{
    switch (a->type) {
    case ACT_KEY:
        s_held[slot] = a;
        send_keyboard(0, 0, false);
        break;
    case ACT_CONSUMER:
        s_held[slot] = a;
        s_consumer_down = a->usage;
        send_consumer(a->usage);
        break;
    case ACT_MACRO:
        run_macro(a->macro);
        break;
    case ACT_PROFILE_NEXT:
        next_profile();
        break;
    case ACT_NONE:
        break;
    }
}

static void release(int slot)
{
    const action_t *a = s_held[slot];
    if (!a) {
        return;
    }
    s_held[slot] = NULL;
    if (a->type == ACT_KEY) {
        send_keyboard(0, 0, false);
    } else if (a->type == ACT_CONSUMER && s_consumer_down == a->usage) {
        s_consumer_down = 0;
        send_consumer(0);
    }
}

/* Giro do encoder: pressiona e solta na hora */
static void tap(const action_t *a)
{
    switch (a->type) {
    case ACT_KEY:
        tap_key(a->mod, a->key, false);
        break;
    case ACT_CONSUMER:
        send_consumer(a->usage);
        send_consumer(s_consumer_down);
        break;
    case ACT_MACRO:
        run_macro(a->macro);
        break;
    case ACT_PROFILE_NEXT:
        next_profile();
        break;
    case ACT_NONE:
        break;
    }
}

static void logic_task(void *arg)
{
    input_event_t ev;
    for (;;) {
        if (xQueueReceive(s_ctx->q_events, &ev, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        const profile_t *p = &g_profiles[s_active];
        switch (ev.type) {
        case INPUT_EV_KEY_DOWN:
            press(ev.key, &p->keys[ev.key]);
            break;
        case INPUT_EV_KEY_UP:
            release(ev.key);
            break;
        case INPUT_EV_ENC_DOWN:
            press(ENC_SLOT, &p->enc_press);
            break;
        case INPUT_EV_ENC_UP:
            release(ENC_SLOT);
            break;
        case INPUT_EV_ENC_CW:
            tap(&p->enc_cw);
            break;
        case INPUT_EV_ENC_CCW:
            tap(&p->enc_ccw);
            break;
        }
    }
}

esp_err_t profiles_start(const app_ctx_t *ctx)
{
    s_ctx = ctx;
    s_active = load_profile();
    ESP_LOGI(TAG, "perfil inicial %u: %s", s_active + 1, g_profiles[s_active].name);
    if (xTaskCreatePinnedToCore(logic_task, "logic_task", 4096, NULL,
                                APP_PRIO_LOGIC, NULL, APP_CORE) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
