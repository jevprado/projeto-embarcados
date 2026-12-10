/*
 * Tipos e sinais compartilhados entre os componentes do DeckMacro BLE.
 *
 * Os componentes só conversam por aqui:
 *   - q_events   (input    -> profiles): eventos de tecla e encoder
 *   - q_hid      (profiles -> ble_hid) : relatórios HID prontos para envio
 *   - event group                      : bits de estado (conexão, perfil, sono...)
 *   - app_state_*                      : valores pequenos com um único escritor
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_KEY_COUNT 8

/* ---------- q_events ---------- */

typedef enum {
    INPUT_EV_KEY_DOWN,   /* tecla K1..K8 pressionada (campo key = 0..7) */
    INPUT_EV_KEY_UP,     /* tecla K1..K8 solta */
    INPUT_EV_ENC_CW,     /* encoder girou um detente no sentido horário */
    INPUT_EV_ENC_CCW,    /* encoder girou um detente no sentido anti-horário */
    INPUT_EV_ENC_DOWN,   /* botão do encoder pressionado */
    INPUT_EV_ENC_UP,     /* botão do encoder solto */
} input_event_type_t;

typedef struct {
    input_event_type_t type;
    uint8_t key;
} input_event_t;

/* ---------- q_hid ---------- */

#define HID_REPORT_ID_KEYBOARD 1   /* 8 bytes: [mod][0][k1..k6] */
#define HID_REPORT_ID_CONSUMER 2   /* 2 bytes: usage little-endian */
#define HID_REPORT_MAX_LEN     8

typedef struct {
    uint8_t report_id;
    uint8_t len;
    uint8_t data[HID_REPORT_MAX_LEN];
} hid_report_t;

/* ---------- event group ---------- */

#define APP_BIT_BLE_CONNECTED   BIT0  /* ble_hid: host conectado */
#define APP_BIT_ADVERTISING     BIT1  /* ble_hid: anunciando */
#define APP_BIT_PROFILE_CHANGED BIT2  /* profiles seta, ui limpa após o aviso */
#define APP_BIT_LOW_BATTERY     BIT3  /* power: bateria abaixo de 15 % */
#define APP_BIT_ACTIVITY        BIT4  /* input seta, power limpa (conta inatividade) */
#define APP_BIT_PASSKEY         BIT5  /* ble_hid: há senha de pareamento a exibir */
#define APP_BIT_HID_DROPPED     BIT6  /* ble_hid: relatório descartado (sem conexão) */
#define APP_BIT_SLEEP_REQUEST   BIT7  /* power: vai entrar em deep sleep */
#define APP_BIT_UI_OFF          BIT8  /* ui: display e LED apagados, pode dormir */

typedef struct {
    QueueHandle_t q_events;     /* input_event_t */
    QueueHandle_t q_hid;        /* hid_report_t */
    EventGroupHandle_t events;  /* APP_BIT_* */
} app_ctx_t;

/** Cria as filas e o event group. Chamado uma vez em app_main. */
esp_err_t app_ctx_create(app_ctx_t *ctx);

/* ---------- estado compartilhado (um escritor por campo) ---------- */

#define APP_PASSKEY_NONE UINT32_MAX

void app_state_set_battery(uint8_t percent);   /* escritor: power */
uint8_t app_state_battery(void);

void app_state_set_passkey(uint32_t passkey);  /* escritor: ble_hid */
uint32_t app_state_passkey(void);

/* ---------- prioridades e núcleo das tarefas (Seção 3.3) ---------- */

#define APP_CORE            1   /* núcleo 0 fica com o host NimBLE */
#define APP_PRIO_INPUT      10  /* alta */
#define APP_PRIO_LOGIC      6   /* média */
#define APP_PRIO_HID        6   /* média */
#define APP_PRIO_UI         3   /* baixa */
#define APP_PRIO_POWER      2   /* baixa */

#ifdef __cplusplus
}
#endif
