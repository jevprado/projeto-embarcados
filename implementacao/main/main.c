/*
 * DeckMacro BLE — teclado de macros e controlador multimídia sem fio (ESP32).
 * FSE/UnB — Trabalho Final.
 *
 * app_main só monta o sistema: NVS, filas e event group, e inicia cada
 * componente. Toda a lógica roda nas tarefas FreeRTOS dos componentes.
 */
#include "app_common.h"
#include "ble_hid.h"
#include "esp_log.h"
#include "input.h"
#include "nvs_flash.h"
#include "power.h"
#include "profiles.h"
#include "ui.h"

static const char *TAG = "main";

/* Vive durante todo o programa: os componentes guardam o ponteiro */
static app_ctx_t s_ctx;

static void init_nvs(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void)
{
    ESP_LOGI(TAG, "DeckMacro BLE iniciando");

    init_nvs();                         /* perfis e bonds BLE */
    ESP_ERROR_CHECK(app_ctx_create(&s_ctx));

    /* Ordem: quem consome sobe antes de quem produz */
    ESP_ERROR_CHECK(ui_start(&s_ctx));
    ESP_ERROR_CHECK(ble_hid_start(&s_ctx));
    ESP_ERROR_CHECK(profiles_start(&s_ctx));
    ESP_ERROR_CHECK(power_start(&s_ctx));
    ESP_ERROR_CHECK(input_start(&s_ctx));

    ESP_LOGI(TAG, "todas as tarefas iniciadas");
}
