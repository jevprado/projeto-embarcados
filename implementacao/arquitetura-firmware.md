# Implementação — DeckMacro BLE (ESP-IDF)

Firmware do protótipo, escrito em C sobre o **ESP-IDF 5.4** com **FreeRTOS** e a pilha Bluetooth **NimBLE**. Segue a arquitetura proposta na **Seção 3.3** do [`README.md`](../README.md) principal. A pinagem está em [`hardware/pinagem.md`](../hardware/pinagem.md).

## Estrutura

```text
implementacao/
├── CMakeLists.txt          ← projeto ESP-IDF
├── sdkconfig.defaults      ← BLE com NimBLE + serviço HID, FreeRTOS a 1 kHz, app grande
├── main/
│   └── main.c              ← app_main: NVS, filas, event group e início dos componentes
└── components/
    ├── common/             ← tipos, filas, bits do event group, pinagem, opções (Kconfig)
    ├── input/              ← input_task: teclas (debounce) e encoder (PCNT)
    ├── profiles/           ← logic_task: perfis, macros e NVS
    ├── ble_hid/            ← hid_task + NimBLE: HID over GATT, anúncio, pareamento
    ├── ui/                 ← ui_task: OLED, LED RGB e buzzer
    └── power/              ← power_task: bateria, inatividade e deep sleep
```

## Tarefas e comunicação

| Tarefa | Componente | Prioridade | Período / gatilho | Produz | Consome |
| ------ | ---------- | ---------- | ----------------- | ------ | ------- |
| `input_task` | input | 10 | 1 ms | `q_events`, bit `ACTIVITY` | GPIO, PCNT |
| `logic_task` | profiles | 6 | bloqueada em `q_events` | `q_hid`, bit `PROFILE_CHANGED` | `q_events` |
| `hid_task` | ble_hid | 6 | bloqueada em `q_hid` (1 s para bateria) | relatórios BLE, bit `HID_DROPPED` | `q_hid` |
| host NimBLE | ble_hid | ESP-IDF, núcleo 0 | eventos de rádio | bits `BLE_CONNECTED`, `ADVERTISING`, `PASSKEY` | — |
| `ui_task` | ui | 3 | 10 ms | bit `UI_OFF` | event group |
| `power_task` | power | 2 | 1 s | bits `LOW_BATTERY`, `SLEEP_REQUEST` | bit `ACTIVITY` |

As tarefas da aplicação rodam no **núcleo 1**; o host NimBLE fica no **núcleo 0**.

## Regras de dependência

- Cada componente é dono de **uma tarefa** e dos **periféricos** que ela usa; nenhum outro componente acessa esses periféricos.
- A comunicação entre componentes passa só por `q_events`, `q_hid`, pelo *event group* e pelos dois valores de `app_state_*` (bateria e senha). Tudo isso é declarado em `components/common/include/app_common.h` e criado em `main/`.
- `profiles` não conhece BLE: gera relatórios HID; quem decide se envia ou descarta é `ble_hid`. Trocar o transporte por USB (ESP32-S3, alternativa D) não mexe na lógica de macros.
- `ui` lê os nomes e legendas dos perfis em `profiles` (só leitura). É a única dependência entre componentes de tarefa.

## Opções (`idf.py menuconfig` → **DeckMacro BLE**)

| Opção | Padrão | Para que serve |
| ----- | ------ | -------------- |
| Nome anunciado no Bluetooth | `DeckMacro BLE` | Nome que aparece no computador |
| Pareamento com senha no OLED | desligado | Liga a proteção contra MITM (desafio 4 da Seção 3.3) |
| Pulsos do PCNT por detente | 4 | Use 2 se um clique do encoder gerar dois passos |
| Inverter o sentido do encoder | desligado | Se horário/anti-horário estiverem trocados |
| LED RGB de anodo comum | desligado | Para LED com o pino comum no 3V3 |
| Endereço I2C / altura / girar OLED | 0x3C / 64 / não | Ajustes do display |
| Bipes no buzzer | ligado | |
| Medir bateria no GPIO 35 | desligado | Só com bateria e divisor montados |
| Tempo até dormir (anunciando / conectado) | 120 s / 600 s | 0 desativa o deep sleep |

## Como compilar e gravar

Com o ESP-IDF 5.4 instalado:

```bash
cd implementacao
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

Sem instalar o ESP-IDF, dá para compilar com Docker (a gravação precisa do `esptool` ou do ESP-IDF na máquina com a placa):

```bash
cd implementacao
docker run --rm -u $(id -u):$(id -g) -e HOME=/tmp -v "$PWD":/project -w /project espressif/idf:v5.4.1 idf.py build
```

No Windows/WSL, a porta da placa costuma ser `COMx` no Windows; grave pelo ESP-IDF do Windows ou repasse a USB para o WSL com `usbipd`.

## Como usar

1. Ligue a placa. O LED pisca em azul e o OLED mostra **Pareando**.
2. No computador ou celular, procure dispositivos Bluetooth e escolha **DeckMacro BLE**. Com a senha ligada, digite o número de 6 dígitos que aparece no OLED.
3. Conectado, o LED fica na cor do perfil e o OLED mostra a legenda das teclas.
4. **K8** troca de perfil (Mídia → Edição → Código). O perfil fica salvo e volta depois de desligar.
5. Sem uso, a placa dorme. **Clique no encoder** para acordar; ela reconecta sozinha ao host já pareado.

Para apagar os pareamentos salvos: `idf.py -p PORTA erase-flash` e grave de novo.
