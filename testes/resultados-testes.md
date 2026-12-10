# Resultados dos testes

Como executar cada teste: [`roteiro-testes.md`](roteiro-testes.md). Critérios de aceitação: **Seção 3.3** do [`README.md`](../README.md) principal.

**Firmware testado (commit):** _____ · **Placa:** ESP32-WROOM-32 DevKit · **Responsável:** _____

## Resumo

| ID | Teste | Data | Resultado | Evidência |
| -- | ----- | ---- | --------- | --------- |
| B1–B5 | Bancada (boot, OLED, teclas, K8, encoder) | | | |
| T1 | Enumeração BLE | | | |
| T2 | Relatórios de teclado | | | |
| T3 | Consumer control | | | |
| T4 | Debounce | | | |
| T5 | Latência | | | |
| T6 | Reconexão | | | |
| T7 | Perfis | | | |
| T8 | Consumo | | | |
| T9 | Robustez | | | |

Resultado: ✅ passou · ⚠️ passou com ressalva · ❌ falhou

## Detalhes

### T1 — Enumeração BLE

| Host (sistema e versão) | Pareou sem driver? | Aparece como teclado? | Observação |
| ----------------------- | ------------------ | --------------------- | ---------- |
| Windows | | | |
| Linux | | | |
| Android | | | |

Variante com senha: _____

### T2 — Relatórios de teclado

Host: _____ · Atalhos com falha: _____ · Contagem de `x` (esperado 50): _____

### T3 — Consumer control

Host e player: _____ · Comandos sem efeito: _____

### T4 — Debounce (100 toques cada, esperado 100)

| K1 | K2 | K3 | K4 | K5 | K6 | K7 | Encoder | K8 (3 × 30, volta ao inicial?) |
| -- | -- | -- | -- | -- | -- | -- | ------- | ------------------------------ |
| | | | | | | | | |

### T5 — Latência

Host: _____ · Intervalo de conexão (log): _____ ms · Vídeo: _____ fps

| # | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| - | - | - | - | - | - | - | - | - | - | -- |
| ms | | | | | | | | | | |
| **#** | **11** | **12** | **13** | **14** | **15** | **16** | **17** | **18** | **19** | **20** |
| ms | | | | | | | | | | |

**Mediana:** _____ ms (meta < 50 ms)

### T6 — Reconexão (meta < 5 s, sem novo pareamento)

| Situação | Windows | Linux | Android |
| -------- | ------- | ----- | ------- |
| Bluetooth do host desligado/ligado | | | |
| Reset da placa | | | |
| Acordar do deep sleep | | | |

### T7 — Perfis

| Perfil antes de desligar | Perfil ao religar | Mapeamento certo? |
| ------------------------ | ----------------- | ----------------- |
| 3 · Codigo | | |
| 2 · Edicao | | |
| 1 · Midia | | |

### T8 — Consumo

Método (medidor USB ou fonte no VIN): _____

| Estado | Corrente (mA) |
| ------ | ------------- |
| Anunciando | |
| Conectado, ocioso | |
| Conectado, em uso | |
| Deep sleep | |

### T9 — Robustez

Início: _____ · Fim: _____ · Reinícios/watchdog no log: _____ · Desconexões (motivo): _____

Evidências (vídeos, prints, logs) ficam em subpastas por teste, por exemplo `testes/T5-latencia/`. Vídeos grandes devem ser linkados, não versionados.
