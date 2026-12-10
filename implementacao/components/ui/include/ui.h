#pragma once

#include "app_common.h"

/**
 * Inicia OLED, LED RGB e buzzer e a ui_task. Se o OLED não responder, a tarefa
 * segue só com LED e buzzer (o resto do firmware não depende do display).
 */
esp_err_t ui_start(const app_ctx_t *ctx);
