# common — contrato entre os componentes

Não tem tarefa. Guarda o que os outros componentes precisam combinar entre si:

| Arquivo | Conteúdo |
| ------- | -------- |
| `include/app_common.h` | `input_event_t` (fila `q_events`), `hid_report_t` (fila `q_hid`), bits `APP_BIT_*` do *event group*, prioridades e núcleo das tarefas, `app_state_*` (bateria e senha de pareamento) |
| `include/board_pins.h` | Pinagem — igual a [`hardware/pinagem.md`](../../../hardware/pinagem.md) |
| `include/hid_codes.h` | Códigos das HID Usage Tables usados nos perfis |
| `Kconfig` | Menu **DeckMacro BLE** do `menuconfig` |

## Bits do event group

| Bit | Quem seta | Quem limpa / lê |
| --- | --------- | --------------- |
| `BLE_CONNECTED` | ble_hid | ble_hid / ui, power, hid_task |
| `ADVERTISING` | ble_hid | ble_hid / ui |
| `PROFILE_CHANGED` | profiles | ui (depois do bipe e do LED) |
| `LOW_BATTERY` | power | power / ui |
| `ACTIVITY` | input | power (zera a contagem de inatividade) |
| `PASSKEY` | ble_hid | ble_hid / ui (mostra a senha), power (não dorme) |
| `HID_DROPPED` | hid_task | ui (bipe grave + LED vermelho) |
| `SLEEP_REQUEST` | power | ui (apaga display e LED) |
| `UI_OFF` | ui | power (pode dormir) |
