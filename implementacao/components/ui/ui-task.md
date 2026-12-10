# ui — `ui_task`

- **Prioridade:** 3 (baixa) · **Período:** 10 ms (redesenha o OLED só quando algo muda, ou a cada 1 s)
- **Responsabilidade:** mostrar no OLED o perfil, o estado da conexão, a legenda das teclas e do encoder e a bateria; acender o LED e tocar os bipes. Quando `power` pede para dormir, apaga tudo e avisa com `UI_OFF`.
- **Periféricos:** I2C nos GPIO 21/22 (OLED SSD1306 via `esp_lcd`) · LEDC nos GPIO 16/5/15 (LED RGB) · LEDC no GPIO 17 (buzzer passivo).
- **Sem OLED:** se o display não responder, o firmware segue só com LED e buzzer.

## Arquivos

- `ui.c` — a tarefa, as telas e a lógica do LED e dos bipes.
- `oled.c` — framebuffer de 1 bit, texto 5×7 e texto ampliado 2× (senha).
- `font5x7.c` — fonte ASCII.
- `feedback.c` — LED RGB (3 canais PWM) e fila de notas do buzzer.

## Sinais

| Situação | LED | Buzzer |
| -------- | --- | ------ |
| Anunciando | Azul, piscada curta a cada 1 s | — |
| Conectado | Cor do perfil (verde, amarelo, roxo) | Dois tons subindo |
| Desconectou | Azul piscando | Dois tons descendo |
| Troca de perfil | Clarão na cor do novo perfil | 1, 2 ou 3 bipes |
| Tecla sem conexão | Clarão vermelho | Bipe grave |
| Mostrando senha | Azul piscando rápido | — |
| Bateria baixa (conectado) | Piscada vermelha a cada 2 s | — |
