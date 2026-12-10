# input — `input_task`

- **Prioridade:** 10 (alta) · **Período:** 1 ms (`vTaskDelayUntil`, FreeRTOS a 1 kHz)
- **Responsabilidade:** ler as 8 teclas e o botão do encoder com *debounce* por integração (o estado só muda depois de 5 leituras seguidas iguais, ou seja, 5 ms estável) e ler o giro do encoder pelo **PCNT** em quadratura x4 com filtro de *glitch*. Publica `input_event_t` em `q_events` e seta `APP_BIT_ACTIVITY`.
- **Periféricos:** GPIO 32, 33, 25, 26, 27, 14, 13, 23 (teclas, *pull-up* interno) · PCNT nos GPIO 18/19 (encoder A/B) · GPIO 4 (botão do encoder).
- **Detalhe:** no boot o estado inicial é o lido no pino. Assim, o clique que acordou a placa do *deep sleep* não vira um comando de "mudo".
- **Testes:** T4.
