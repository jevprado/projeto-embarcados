/*
 * ble_hid — HID over GATT (HOGP) com esp_hid + NimBLE.
 *
 *   - esp_hid cria os serviços GATT a partir do descritor de relatório
 *   - este arquivo cuida de anúncio, segurança (bonding em NVS) e parâmetros
 *     de conexão, e roda a hid_task que envia o que chega em q_hid
 */
#include "ble_hid.h"

#include <string.h>
#include "esp_check.h"
#include "esp_hid_common.h"
#include "esp_hidd.h"
#include "esp_log.h"
#include "esp_random.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"

static const char *TAG = "ble_hid";

#define HID_SVC_UUID16      0x1812
#define BATTERY_POLL_MS     1000
#define SEND_RETRIES        5
#define SEND_RETRY_DELAY_MS 5

/* Intervalo de conexão pedido ao host: 7,5–15 ms, latência de periférico 4,
 * timeout de supervisão 4 s. O host pode recusar (ver teste T5). */
#define CONN_ITVL_MIN   6    /* x1,25 ms */
#define CONN_ITVL_MAX   12
#define CONN_LATENCY    4
#define CONN_SUP_TMO    400  /* x10 ms */

void ble_store_config_init(void);   /* sem header público no ESP-IDF */

/* Descritor composto: Report ID 1 = teclado, Report ID 2 = consumer control */
static const uint8_t s_report_map[] = {
    0x05, 0x01,        /* Usage Page (Generic Desktop) */
    0x09, 0x06,        /* Usage (Keyboard) */
    0xA1, 0x01,        /* Collection (Application) */
    0x85, HID_REPORT_ID_KEYBOARD,
    0x05, 0x07,        /*   Usage Page (Keyboard/Keypad) */
    0x19, 0xE0,        /*   Usage Minimum (Left Control) */
    0x29, 0xE7,        /*   Usage Maximum (Right GUI) */
    0x15, 0x00,        /*   Logical Minimum (0) */
    0x25, 0x01,        /*   Logical Maximum (1) */
    0x75, 0x01,        /*   Report Size (1) */
    0x95, 0x08,        /*   Report Count (8) */
    0x81, 0x02,        /*   Input (Data, Var, Abs) — modificadores */
    0x95, 0x01,        /*   Report Count (1) */
    0x75, 0x08,        /*   Report Size (8) */
    0x81, 0x01,        /*   Input (Const) — reservado */
    0x95, 0x05,        /*   Report Count (5) */
    0x75, 0x01,        /*   Report Size (1) */
    0x05, 0x08,        /*   Usage Page (LEDs) */
    0x19, 0x01,        /*   Usage Minimum (Num Lock) */
    0x29, 0x05,        /*   Usage Maximum (Kana) */
    0x91, 0x02,        /*   Output (Data, Var, Abs) — LEDs do teclado */
    0x95, 0x01,        /*   Report Count (1) */
    0x75, 0x03,        /*   Report Size (3) */
    0x91, 0x01,        /*   Output (Const) */
    0x95, 0x06,        /*   Report Count (6) */
    0x75, 0x08,        /*   Report Size (8) */
    0x15, 0x00,        /*   Logical Minimum (0) */
    0x25, 0x73,        /*   Logical Maximum (0x73 = F24, cobre F13) */
    0x05, 0x07,        /*   Usage Page (Keyboard/Keypad) */
    0x19, 0x00,        /*   Usage Minimum (0) */
    0x29, 0x73,        /*   Usage Maximum (0x73) */
    0x81, 0x00,        /*   Input (Data, Array) — até 6 teclas */
    0xC0,              /* End Collection */

    0x05, 0x0C,        /* Usage Page (Consumer) */
    0x09, 0x01,        /* Usage (Consumer Control) */
    0xA1, 0x01,        /* Collection (Application) */
    0x85, HID_REPORT_ID_CONSUMER,
    0x15, 0x00,        /*   Logical Minimum (0) */
    0x26, 0xFF, 0x03,  /*   Logical Maximum (0x3FF) */
    0x19, 0x00,        /*   Usage Minimum (0) */
    0x2A, 0xFF, 0x03,  /*   Usage Maximum (0x3FF) */
    0x75, 0x10,        /*   Report Size (16) */
    0x95, 0x01,        /*   Report Count (1) */
    0x81, 0x00,        /*   Input (Data, Array) */
    0xC0,              /* End Collection */
};

static esp_hid_raw_report_map_t s_maps[] = {
    { .data = s_report_map, .len = sizeof(s_report_map) },
};

static esp_hid_device_config_t s_hid_config = {
    .vendor_id = 0x16C0,           /* VID/PID compartilhados para protótipos */
    .product_id = 0x05DF,
    .version = 0x0100,
    .device_name = CONFIG_DECKMACRO_DEVICE_NAME,
    .manufacturer_name = "FSE UnB",
    .serial_number = "0001",
    .report_maps = s_maps,
    .report_maps_len = 1,
};

static const app_ctx_t *s_ctx;
static esp_hidd_dev_t *s_hid_dev;
static uint8_t s_own_addr_type;

static int gap_event(struct ble_gap_event *event, void *arg);

/* ---------- anúncio ---------- */

static void start_advertising(void)
{
    struct ble_hs_adv_fields fields = { 0 };
    static const ble_uuid16_t hid_uuid = BLE_UUID16_INIT(HID_SVC_UUID16);
    const char *name = ble_svc_gap_device_name();

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.appearance = ESP_HID_APPEARANCE_KEYBOARD;
    fields.appearance_is_present = 1;
    fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;
    fields.tx_pwr_lvl_is_present = 1;
    fields.uuids16 = &hid_uuid;
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 1;
    fields.name = (const uint8_t *)name;
    fields.name_len = strlen(name);
    fields.name_is_complete = 1;

    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_set_fields: %d", rc);
        return;
    }

    struct ble_gap_adv_params params = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,
        .disc_mode = BLE_GAP_DISC_MODE_GEN,
        .itvl_min = BLE_GAP_ADV_ITVL_MS(30),   /* recomendado para HID: 30–50 ms */
        .itvl_max = BLE_GAP_ADV_ITVL_MS(50),
    };
    /* Sem prazo: quem decide dormir por inatividade é a power_task */
    rc = ble_gap_adv_start(s_own_addr_type, NULL, BLE_HS_FOREVER, &params, gap_event, NULL);
    if (rc != 0 && rc != BLE_HS_EALREADY) {
        ESP_LOGE(TAG, "ble_gap_adv_start: %d", rc);
        return;
    }
    xEventGroupSetBits(s_ctx->events, APP_BIT_ADVERTISING);
    ESP_LOGI(TAG, "anunciando como \"%s\"", name);
}

static void request_fast_connection(uint16_t conn_handle)
{
    const struct ble_gap_upd_params p = {
        .itvl_min = CONN_ITVL_MIN,
        .itvl_max = CONN_ITVL_MAX,
        .latency = CONN_LATENCY,
        .supervision_timeout = CONN_SUP_TMO,
    };
    int rc = ble_gap_update_params(conn_handle, &p);
    if (rc != 0) {
        ESP_LOGW(TAG, "pedido de parâmetros de conexão recusado: %d", rc);
    }
}

static void clear_passkey(void)
{
    app_state_set_passkey(APP_PASSKEY_NONE);
    xEventGroupClearBits(s_ctx->events, APP_BIT_PASSKEY);
}

/* ---------- eventos GAP da conexão (contexto do host NimBLE) ---------- */

static int gap_event(struct ble_gap_event *event, void *arg)
{
    struct ble_gap_conn_desc desc;

    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            ESP_LOGI(TAG, "conectado (handle %d)", event->connect.conn_handle);
            xEventGroupClearBits(s_ctx->events, APP_BIT_ADVERTISING);
            xEventGroupSetBits(s_ctx->events, APP_BIT_BLE_CONNECTED);
            /* Pede criptografia já; com host com bond, reaproveita as chaves salvas */
            ble_gap_security_initiate(event->connect.conn_handle);
        } else {
            ESP_LOGW(TAG, "falha na conexão: %d", event->connect.status);
            start_advertising();
        }
        return 0;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "desconectado (motivo 0x%x)", event->disconnect.reason);
        xEventGroupClearBits(s_ctx->events, APP_BIT_BLE_CONNECTED);
        clear_passkey();
        start_advertising();
        return 0;

    case BLE_GAP_EVENT_ADV_COMPLETE:
        xEventGroupClearBits(s_ctx->events, APP_BIT_ADVERTISING);
        if (!(xEventGroupGetBits(s_ctx->events) & APP_BIT_BLE_CONNECTED)) {
            start_advertising();
        }
        return 0;

    case BLE_GAP_EVENT_ENC_CHANGE:
        clear_passkey();
        if (event->enc_change.status == 0) {
            ESP_LOGI(TAG, "enlace criptografado");
            request_fast_connection(event->enc_change.conn_handle);
        } else {
            ESP_LOGW(TAG, "falha na criptografia: %d", event->enc_change.status);
        }
        return 0;

    case BLE_GAP_EVENT_CONN_UPDATE:
        if (ble_gap_conn_find(event->conn_update.conn_handle, &desc) == 0) {
            ESP_LOGI(TAG, "intervalo de conexão %.2f ms, latência %d",
                     desc.conn_itvl * 1.25f, desc.conn_latency);
        }
        return 0;

    case BLE_GAP_EVENT_REPEAT_PAIRING:
        /* O host apagou o bond e quer parear de novo: descarta o bond antigo */
        if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc) == 0) {
            ble_store_util_delete_peer(&desc.peer_id_addr);
        }
        return BLE_GAP_REPEAT_PAIRING_RETRY;

    case BLE_GAP_EVENT_PASSKEY_ACTION: {
        struct ble_sm_io io = { .action = event->passkey.params.action };
        if (io.action == BLE_SM_IOACT_DISP) {
            io.passkey = esp_random() % 1000000;
            app_state_set_passkey(io.passkey);
            xEventGroupSetBits(s_ctx->events, APP_BIT_PASSKEY);
            ESP_LOGI(TAG, "senha de pareamento: %06lu", (unsigned long)io.passkey);
        } else if (io.action == BLE_SM_IOACT_NUMCMP) {
            io.numcmp_accept = 1;
        } else {
            ESP_LOGW(TAG, "ação de pareamento %d não suportada", io.action);
            return 0;
        }
        ble_sm_inject_io(event->passkey.conn_handle, &io);
        return 0;
    }

    default:
        return 0;
    }
}

/* ---------- eventos do esp_hid ---------- */

static void hidd_event(void *handler_args, esp_event_base_t base, int32_t id, void *event_data)
{
    esp_hidd_event_data_t *param = event_data;
    switch ((esp_hidd_event_t)id) {
    case ESP_HIDD_START_EVENT: {
        /* Postado quando o host NimBLE sincroniza com o controlador */
        int rc = ble_hs_util_ensure_addr(0);
        if (rc == 0) {
            rc = ble_hs_id_infer_auto(0, &s_own_addr_type);
        }
        if (rc != 0) {
            ESP_LOGE(TAG, "sem endereço BLE: %d", rc);
            return;
        }
        start_advertising();
        break;
    }
    case ESP_HIDD_OUTPUT_EVENT:
        /* LEDs do teclado (Caps Lock etc.) — não usados no protótipo */
        ESP_LOGD(TAG, "output report id %d, %d bytes", param->output.report_id, param->output.length);
        break;
    default:
        break;
    }
}

/* ---------- hid_task ---------- */

static bool report_is_empty(const hid_report_t *r)
{
    for (int i = 0; i < r->len; i++) {
        if (r->data[i]) {
            return false;
        }
    }
    return true;
}

static void hid_task(void *arg)
{
    hid_report_t r;
    uint8_t battery_sent = 0xFF;

    for (;;) {
        if (xQueueReceive(s_ctx->q_hid, &r, pdMS_TO_TICKS(BATTERY_POLL_MS)) == pdTRUE) {
            const bool up = (xEventGroupGetBits(s_ctx->events) & APP_BIT_BLE_CONNECTED)
                            && esp_hidd_dev_connected(s_hid_dev);
            if (!up) {
                /* Só avisa a UI nos relatórios "pressionar", não nos de "soltar" */
                if (!report_is_empty(&r)) {
                    xEventGroupSetBits(s_ctx->events, APP_BIT_HID_DROPPED);
                }
                continue;
            }
            esp_err_t err = ESP_FAIL;
            for (int i = 0; i < SEND_RETRIES && err != ESP_OK; i++) {
                err = esp_hidd_dev_input_set(s_hid_dev, 0, r.report_id, r.data, r.len);
                if (err != ESP_OK) {
                    vTaskDelay(pdMS_TO_TICKS(SEND_RETRY_DELAY_MS));
                }
            }
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "relatório %d não enviado: %s", r.report_id, esp_err_to_name(err));
            }
        }

        const uint8_t battery = app_state_battery();
        if (battery != battery_sent && esp_hidd_dev_battery_set(s_hid_dev, battery) == ESP_OK) {
            battery_sent = battery;
        }
    }
}

static void host_task(void *param)
{
    nimble_port_run();              /* só retorna após nimble_port_stop() */
    nimble_port_freertos_deinit();
}

esp_err_t ble_hid_start(const app_ctx_t *ctx)
{
    s_ctx = ctx;

    ESP_RETURN_ON_ERROR(nimble_port_init(), TAG, "nimble_port_init");

    /* Segurança: LE Secure Connections + bonding (chaves salvas em NVS) */
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_sc = 1;
#if CONFIG_DECKMACRO_BLE_PASSKEY
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_DISP_ONLY;
    ble_hs_cfg.sm_mitm = 1;
#else
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_NO_IO;
    ble_hs_cfg.sm_mitm = 0;
#endif
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;

    /* Registra os serviços HID/BAS/DIS e os callbacks de sync do host */
    ESP_RETURN_ON_ERROR(esp_hidd_dev_init(&s_hid_config, ESP_HID_TRANSPORT_BLE, hidd_event, &s_hid_dev),
                        TAG, "esp_hidd_dev_init");
    ble_svc_gap_device_name_set(CONFIG_DECKMACRO_DEVICE_NAME);

    ble_store_config_init();
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    if (xTaskCreatePinnedToCore(hid_task, "hid_task", 4096, NULL,
                                APP_PRIO_HID, NULL, APP_CORE) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    nimble_port_freertos_init(host_task);
    return ESP_OK;
}
