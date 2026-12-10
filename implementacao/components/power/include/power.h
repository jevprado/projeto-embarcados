#pragma once

#include "app_common.h"

/**
 * Inicia a power_task (1 Hz): mede a bateria (se habilitada), conta a
 * inatividade e entra em deep sleep, acordando pelo botão do encoder.
 */
esp_err_t power_start(const app_ctx_t *ctx);
