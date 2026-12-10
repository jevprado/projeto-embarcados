#pragma once

#include "app_common.h"

/**
 * Sobe a pilha NimBLE com o perfil HID over GATT (HID 0x1812, Battery 0x180F,
 * Device Information 0x180A), começa a anunciar e inicia a hid_task, que
 * consome ctx->q_hid e envia os relatórios ao host conectado.
 */
esp_err_t ble_hid_start(const app_ctx_t *ctx);
