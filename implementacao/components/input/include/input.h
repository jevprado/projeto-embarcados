#pragma once

#include "app_common.h"

/**
 * Configura GPIOs das teclas e o PCNT do encoder e inicia a input_task.
 * A tarefa publica input_event_t em ctx->q_events e seta APP_BIT_ACTIVITY.
 */
esp_err_t input_start(const app_ctx_t *ctx);
