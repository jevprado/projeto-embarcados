# ble_hid — `hid_task` + host NimBLE

- **Prioridade:** 6 (média) · **Gatilho:** bloqueada em `q_hid`; acorda a cada 1 s para atualizar a bateria
- **Responsabilidade:** subir o NimBLE com o perfil **HID over GATT** pelo componente `esp_hid` — HID Service (0x1812), Battery Service (0x180F) e Device Information (0x180A). Anunciar como teclado (aparência 0x03C1), parear com **LE Secure Connections** e *bonding* salvo na NVS, pedir intervalo de conexão curto (7,5–15 ms) e enviar os relatórios que chegam em `q_hid`.
- **Sem conexão:** o relatório é descartado e a UI avisa (bit `HID_DROPPED`).
- **Pareamento:** por padrão é "Just Works". Com a opção de senha ligada no `menuconfig`, o OLED mostra 6 dígitos para digitar no host.
- **Descritor HID:** Report ID 1 = teclado (8 bytes, até 6 teclas, cobre F13–F24); Report ID 2 = *consumer control* (16 bits).
- **Testes:** T1, T5, T6.
