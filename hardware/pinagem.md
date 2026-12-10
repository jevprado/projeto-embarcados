# Pinagem do protótipo

Pinagem usada pelo firmware em [`implementacao/`](../implementacao/arquitetura-firmware.md). É a mesma de `implementacao/components/common/include/board_pins.h`; se mudar um, mude o outro.

**Placa:** ESP32 DevKit com módulo ESP32-WROOM-32. Os pinos de *strapping* 0, 2 e 12, os pinos da Flash (6–11) e os pinos 34–39 (só entrada, sem *pull-up*) ficam fora das teclas.

## Ligações

| Componente (lista da disciplina) | Pino do módulo | GPIO | Observação |
| -------------------------------- | -------------- | ---- | ---------- |
| Botão K1 | sinal / GND | 32 | *Pull-up* interno, ativo em nível baixo |
| Botão K2 | sinal / GND | 33 | idem |
| Botão K3 | sinal / GND | 25 | idem |
| Botão K4 | sinal / GND | 26 | idem |
| Botão K5 | sinal / GND | 27 | idem |
| Botão K6 | sinal / GND | 14 | idem |
| Botão K7 | sinal / GND | 13 | idem |
| Botão K8 (troca de perfil) | sinal / GND | 23 | idem |
| Encoder Rotativo + Botão | CLK | 18 | Canal A do PCNT |
| | DT | 19 | Canal B do PCNT |
| | SW | 4 | Botão; também acorda do *deep sleep* (ext0) |
| | + / GND | 3V3 / GND | **3,3 V**, não 5 V |
| Tela OLED 0.98" (I2C) | SDA | 21 | I2C a 400 kHz, endereço 0x3C |
| | SCL | 22 | |
| | VCC / GND | 3V3 / GND | |
| Led RGB 5mm | R | 16 | LEDC (PWM) |
| | G | 5 | LEDC (PWM); pino de *strapping*, só pisca no reset |
| | B | 15 | LEDC (PWM); pino de *strapping*, só pisca no reset |
| | − | GND | Catodo comum (ver abaixo) |
| Buzzer Passivo | S / + | 17 | LEDC com frequência variável |
| | − | GND | |
| Bateria (opcional, desligada) | divisor 100k/100k | 35 | ADC1 canal 7 |

## Conferir na montagem

- **Botões:** se o módulo "Botão" tiver 3 pinos (S, +, −), ligue **S** no GPIO e **−** no GND; o + pode ficar solto (o *pull-up* interno já basta) ou ir no 3V3. Se for botão de 4 pernas sem placa, ligue uma perna no GPIO e a diagonal no GND.
- **LED RGB:** a maioria dos módulos de kit é de **catodo comum** (pino "−"). Se o seu for de **anodo comum** (pino comum no 3V3), ative `DeckMacro BLE → LED RGB de anodo comum` no `menuconfig`. Se a placa do LED não tiver resistores soldados, coloque 220–330 Ω em série em R, G e B.
- **OLED:** se a imagem aparecer de cabeça para baixo, ative `Girar a imagem do OLED em 180 graus`. Se o display for de 128×32, ajuste a altura para 32. Se nada aparecer, o log mostra `OLED não respondeu no endereço 0x3C`; alguns módulos usam 0x3D.
- **Encoder:** se um clique gerar dois passos, mude `Pulsos do PCNT por detente` para 2. Se o sentido estiver trocado, ative `Inverter o sentido do encoder`.
