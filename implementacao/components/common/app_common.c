#include "app_common.h"

#define Q_EVENTS_LEN 32
#define Q_HID_LEN    32

static volatile uint8_t s_battery = 100;
static volatile uint32_t s_passkey = APP_PASSKEY_NONE;

esp_err_t app_ctx_create(app_ctx_t *ctx)
{
    ctx->q_events = xQueueCreate(Q_EVENTS_LEN, sizeof(input_event_t));
    ctx->q_hid = xQueueCreate(Q_HID_LEN, sizeof(hid_report_t));
    ctx->events = xEventGroupCreate();
    if (!ctx->q_events || !ctx->q_hid || !ctx->events) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void app_state_set_battery(uint8_t percent)
{
    s_battery = percent > 100 ? 100 : percent;
}

uint8_t app_state_battery(void)
{
    return s_battery;
}

void app_state_set_passkey(uint32_t passkey)
{
    s_passkey = passkey;
}

uint32_t app_state_passkey(void)
{
    return s_passkey;
}
