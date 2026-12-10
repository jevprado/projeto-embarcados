# Hardware do protótipo

Material de hardware do DeckMacro BLE. A proposta original está na **Seção 3.3** do [`README.md`](../README.md) principal; o que vale para a montagem é o que está nesta pasta.

- [`pinagem.md`](pinagem.md) — ligações de cada componente na ESP32, já com os componentes retirados da lista da disciplina. É a fonte de verdade: o firmware em `implementacao/` segue este arquivo.
- `lista-de-materiais.md` — (a criar) componentes efetivamente usados, com quantidade.
- `esquematico/` — (a criar) esquemático do protótipo (Fritzing, KiCad ou foto de diagrama à mão) e foto da montagem em protoboard.

## Mudanças em relação à proposta do Trabalho 2

| Proposta (Seção 3.3) | Montado | Motivo |
| -------------------- | ------- | ------ |
| LED WS2812 no GPIO 16 (RMT) | LED RGB 5mm nos GPIO 16, 5 e 15 (LEDC) | WS2812 não está na lista da disciplina |
| OLED 0,96" SSD1306 | Tela OLED 0.98" (I2C) da lista | Mesmo controlador e ligação I2C |
| Bateria + TP4056 + divisor | Sem bateria (USB) | Itens fora da lista; o firmware já suporta, desligado no `menuconfig` |
