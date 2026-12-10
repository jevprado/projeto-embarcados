/*
 * Códigos das HID Usage Tables usados pelos perfis.
 * Página 0x07 (Keyboard/Keypad) e página 0x0C (Consumer).
 */
#pragma once

/* Modificadores (bits do primeiro byte do relatório de teclado) */
#define MOD_LCTRL  0x01
#define MOD_LSHIFT 0x02
#define MOD_LALT   0x04
#define MOD_LGUI   0x08

/* Teclado — página 0x07 */
#define KEY_A        0x04
#define KEY_C        0x06
#define KEY_D        0x07
#define KEY_F        0x09
#define KEY_J        0x0D
#define KEY_M        0x10
#define KEY_P        0x13
#define KEY_S        0x16
#define KEY_V        0x19
#define KEY_Z        0x1D
#define KEY_1        0x1E
#define KEY_0        0x27
#define KEY_ENTER    0x28
#define KEY_ESC      0x29
#define KEY_BACKSPACE 0x2A
#define KEY_TAB      0x2B
#define KEY_SPACE    0x2C
#define KEY_MINUS    0x2D
#define KEY_EQUAL    0x2E
#define KEY_F5       0x3E
#define KEY_F12      0x45
#define KEY_PAGEUP   0x4B
#define KEY_PAGEDOWN 0x4E
#define KEY_F13      0x68

/* Consumer — página 0x0C */
#define CC_SCAN_NEXT  0x00B5
#define CC_SCAN_PREV  0x00B6
#define CC_PLAY_PAUSE 0x00CD
#define CC_MUTE       0x00E2
#define CC_VOL_UP     0x00E9
#define CC_VOL_DOWN   0x00EA
