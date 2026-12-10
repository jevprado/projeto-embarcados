# main

`main.c` → `app_main`: inicializa a NVS (perfis e bonds BLE), cria as filas `q_events` e `q_hid` e o *event group* (`app_ctx_create`), e inicia os componentes nesta ordem: `ui`, `ble_hid`, `profiles`, `power`, `input`. Quem consome sobe antes de quem produz, para nenhum evento se perder no boot.

Depois disso `app_main` retorna; todo o trabalho acontece nas tarefas dos componentes.
