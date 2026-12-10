/*
 * power_task — período de 1 s.
 *   - bateria: ADC1 (GPIO 35) com divisor 100k/100k e calibração de fábrica
 *   - inatividade: sem eventos de entrada por X s -> deep sleep
 *   - despertar: ext0 no botão do encoder (GPIO 4, nível baixo)
 */
#include "power.h"

#include "board_pins.h"
#include "driver/rtc_io.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/task.h"

#if CONFIG_DECKMACRO_BATTERY_ENABLE
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#endif

static const char *TAG = "power";

#define PERIOD_MS          1000
#define UI_OFF_TIMEOUT_MS  2000
#define LOW_BATTERY_ON     15    /* % — liga o aviso */
#define LOW_BATTERY_OFF    20    /* % — desliga o aviso (histerese) */

static const app_ctx_t *s_ctx;

#if CONFIG_DECKMACRO_BATTERY_ENABLE

#define BATTERY_CHANNEL    ADC_CHANNEL_7   /* GPIO 35 */
#define BATTERY_EMPTY_MV   3300
#define BATTERY_FULL_MV    4200
#define DIVIDER_RATIO      2

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali;

static void battery_init(void)
{
    const adc_oneshot_unit_init_cfg_t unit = { .unit_id = ADC_UNIT_1 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &s_adc));
    const adc_oneshot_chan_cfg_t chan = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, BATTERY_CHANNEL, &chan));

    const adc_cali_line_fitting_config_t cali = {
        .unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_line_fitting(&cali, &s_cali) != ESP_OK) {
        s_cali = NULL;
        ESP_LOGW(TAG, "sem calibração do ADC no eFuse; leitura aproximada");
    }
}

static uint8_t battery_percent(void)
{
    int raw = 0, mv = 0;
    if (adc_oneshot_read(s_adc, BATTERY_CHANNEL, &raw) != ESP_OK) {
        return app_state_battery();
    }
    if (!s_cali || adc_cali_raw_to_voltage(s_cali, raw, &mv) != ESP_OK) {
        mv = raw * 3900 / 4095;    /* fundo de escala aproximado com 12 dB */
    }
    const int vbat = mv * DIVIDER_RATIO;
    if (vbat <= BATTERY_EMPTY_MV) {
        return 0;
    }
    if (vbat >= BATTERY_FULL_MV) {
        return 100;
    }
    return (uint8_t)((vbat - BATTERY_EMPTY_MV) * 100 / (BATTERY_FULL_MV - BATTERY_EMPTY_MV));
}

static void update_battery(void)
{
    const uint8_t pct = battery_percent();
    app_state_set_battery(pct);
    if (pct <= LOW_BATTERY_ON) {
        xEventGroupSetBits(s_ctx->events, APP_BIT_LOW_BATTERY);
    } else if (pct >= LOW_BATTERY_OFF) {
        xEventGroupClearBits(s_ctx->events, APP_BIT_LOW_BATTERY);
    }
}

#else

static void battery_init(void) {}
static void update_battery(void) {}

#endif

static void enter_deep_sleep(void)
{
    ESP_LOGI(TAG, "inatividade: entrando em deep sleep");
    xEventGroupSetBits(s_ctx->events, APP_BIT_SLEEP_REQUEST);
    xEventGroupWaitBits(s_ctx->events, APP_BIT_UI_OFF, pdFALSE, pdTRUE, pdMS_TO_TICKS(UI_OFF_TIMEOUT_MS));

    /* Se o botão estiver pressionado agora, o chip acordaria na hora */
    while (gpio_get_level(PIN_ENC_SW) == 0) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }

    esp_sleep_enable_ext0_wakeup(PIN_ENC_SW, 0);
    rtc_gpio_pullup_en(PIN_ENC_SW);
    rtc_gpio_pulldown_dis(PIN_ENC_SW);
    esp_deep_sleep_start();
}

static uint32_t timeout_s(bool connected)
{
    return connected ? CONFIG_DECKMACRO_IDLE_CONN_TIMEOUT_S : CONFIG_DECKMACRO_IDLE_ADV_TIMEOUT_S;
}

static void power_task(void *arg)
{
    uint32_t idle_s = 0;
    bool was_connected = false;

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
        update_battery();

        const EventBits_t bits = xEventGroupGetBits(s_ctx->events);
        const bool connected = bits & APP_BIT_BLE_CONNECTED;

        /* Usar o teclado, mudar o estado da conexão ou parear zera o contador */
        if ((bits & (APP_BIT_ACTIVITY | APP_BIT_PASSKEY)) || connected != was_connected) {
            xEventGroupClearBits(s_ctx->events, APP_BIT_ACTIVITY);
            idle_s = 0;
            was_connected = connected;
            continue;
        }

        idle_s++;
        const uint32_t limit = timeout_s(connected);
        if (limit > 0 && idle_s >= limit) {
            enter_deep_sleep();
        }
    }
}

esp_err_t power_start(const app_ctx_t *ctx)
{
    s_ctx = ctx;

    if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
        ESP_LOGI(TAG, "acordou pelo botão do encoder");
    }
    /* Depois do deep sleep o pino fica no domínio RTC; devolve ao GPIO comum */
    rtc_gpio_deinit(PIN_ENC_SW);

    battery_init();
    update_battery();

    if (xTaskCreatePinnedToCore(power_task, "power_task", 3072, NULL,
                                APP_PRIO_POWER, NULL, APP_CORE) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
