/*
 * Pinagem do protótipo (ESP32-WROOM-32 DevKit).
 * Fonte de verdade: hardware/pinagem.md — mantenha os dois iguais.
 */
#pragma once

#include "driver/gpio.h"

/* Teclas K1..K8: entrada com pull-up interno, ativas em nível baixo */
#define PIN_KEY_1 GPIO_NUM_32
#define PIN_KEY_2 GPIO_NUM_33
#define PIN_KEY_3 GPIO_NUM_25
#define PIN_KEY_4 GPIO_NUM_26
#define PIN_KEY_5 GPIO_NUM_27
#define PIN_KEY_6 GPIO_NUM_14
#define PIN_KEY_7 GPIO_NUM_13
#define PIN_KEY_8 GPIO_NUM_23

/* Encoder rotativo: A/B lidos pelo PCNT; SW também acorda do deep sleep (ext0) */
#define PIN_ENC_A  GPIO_NUM_18   /* CLK */
#define PIN_ENC_B  GPIO_NUM_19   /* DT  */
#define PIN_ENC_SW GPIO_NUM_4    /* SW, pino RTC */

/* OLED I2C */
#define PIN_I2C_SDA GPIO_NUM_21
#define PIN_I2C_SCL GPIO_NUM_22

/* LED RGB comum (3 canais LEDC). 5 e 15 são pinos de strapping, mas
 * funcionam como saída depois do boot; o LED só pisca durante o reset. */
#define PIN_LED_R GPIO_NUM_16
#define PIN_LED_G GPIO_NUM_5
#define PIN_LED_B GPIO_NUM_15

/* Buzzer passivo (LEDC) */
#define PIN_BUZZER GPIO_NUM_17

/* Bateria (opcional): divisor 100 kΩ / 100 kΩ no ADC1 canal 7 */
#define PIN_BATTERY GPIO_NUM_35
