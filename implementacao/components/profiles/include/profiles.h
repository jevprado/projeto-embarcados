#pragma once

#include "app_common.h"

#define PROFILE_COUNT 3
#define LABEL_MAX_CHARS 5   /* cabe em 1/4 da largura do OLED */

typedef enum {
    STEP_KEY,     /* toca um atalho (mod + tecla) */
    STEP_TEXT,    /* digita um texto ASCII (layout US; letras, números e espaço valem em qualquer layout) */
    STEP_DELAY,   /* espera delay_ms */
} macro_step_type_t;

typedef struct {
    macro_step_type_t type;
    uint8_t mod;
    uint8_t key;
    const char *text;
    uint16_t delay_ms;
} macro_step_t;

typedef struct {
    const macro_step_t *steps;
    uint8_t count;
} macro_t;

typedef enum {
    ACT_NONE,
    ACT_KEY,           /* modificadores + tecla; segue pressionada enquanto o botão estiver */
    ACT_CONSUMER,      /* comando multimídia (página 0x0C) */
    ACT_MACRO,         /* sequência de passos com atrasos */
    ACT_PROFILE_NEXT,  /* ação local: troca de perfil, nada é enviado ao host */
} action_type_t;

typedef struct {
    action_type_t type;
    uint8_t mod;
    uint8_t key;
    uint16_t usage;
    const macro_t *macro;
    const char *label;   /* até LABEL_MAX_CHARS, sem acentos (fonte ASCII) */
} action_t;

typedef struct {
    const char *name;            /* até 10 caracteres */
    action_t keys[APP_KEY_COUNT];
    action_t enc_cw;
    action_t enc_ccw;
    action_t enc_press;
    const char *enc_label;       /* uma linha do OLED (até 21 caracteres) */
} profile_t;

/** Lê o perfil salvo em NVS e inicia a logic_task (consome q_events, produz q_hid). */
esp_err_t profiles_start(const app_ctx_t *ctx);

uint8_t profiles_active_index(void);
const profile_t *profiles_get(uint8_t index);

/* Tabela definida em profile_table.c */
extern const profile_t g_profiles[PROFILE_COUNT];
