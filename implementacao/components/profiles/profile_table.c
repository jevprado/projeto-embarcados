/*
 * Mapeamento dos controles para comandos HID (Seção 3.3 do relatório).
 * Para mudar uma macro, edite esta tabela e grave o firmware de novo.
 */
#include "hid_codes.h"
#include "profiles.h"

#define KEY(m, k, l)   { .type = ACT_KEY, .mod = (m), .key = (k), .label = (l) }
#define CC(u, l)       { .type = ACT_CONSUMER, .usage = (u), .label = (l) }
#define MACRO(m, l)    { .type = ACT_MACRO, .macro = &(m), .label = (l) }
#define NEXT_PROFILE   { .type = ACT_PROFILE_NEXT, .label = ">Perf" }

/* Macro de exemplo com atraso: digita "git status", espera e confirma com Enter */
static const macro_step_t s_git_status_steps[] = {
    { .type = STEP_TEXT, .text = "git status" },
    { .type = STEP_DELAY, .delay_ms = 50 },
    { .type = STEP_KEY, .key = KEY_ENTER },
};
static const macro_t s_git_status = {
    .steps = s_git_status_steps,
    .count = sizeof(s_git_status_steps) / sizeof(s_git_status_steps[0]),
};

const profile_t g_profiles[PROFILE_COUNT] = {
    {
        .name = "Midia",
        .keys = {
            CC(CC_PLAY_PAUSE, "Play"),
            CC(CC_SCAN_PREV, "|<<"),
            CC(CC_SCAN_NEXT, ">>|"),
            CC(CC_MUTE, "Mudo"),
            KEY(MOD_LCTRL | MOD_LSHIFT, KEY_M, "Mic"),     /* mudo no Teams/Meet */
            KEY(MOD_LGUI | MOD_LSHIFT, KEY_S, "Print"),    /* captura de tela no Windows */
            KEY(0, KEY_F13, "F13"),                        /* livre para macro do usuário */
            NEXT_PROFILE,
        },
        .enc_cw = CC(CC_VOL_UP, "Vol+"),
        .enc_ccw = CC(CC_VOL_DOWN, "Vol-"),
        .enc_press = CC(CC_MUTE, "Mudo"),
        .enc_label = "Gira:volume Clic:mudo",
    },
    {
        .name = "Edicao",
        .keys = {
            KEY(MOD_LCTRL, KEY_C, "Copia"),
            KEY(MOD_LCTRL, KEY_V, "Cola"),
            KEY(MOD_LCTRL, KEY_Z, "Desfz"),
            KEY(MOD_LCTRL | MOD_LSHIFT, KEY_Z, "Refaz"),
            KEY(MOD_LCTRL, KEY_S, "Salva"),
            KEY(MOD_LCTRL, KEY_A, "Tudo"),
            KEY(MOD_LCTRL, KEY_F, "Busca"),
            NEXT_PROFILE,
        },
        .enc_cw = KEY(MOD_LCTRL, KEY_EQUAL, "Zoom+"),
        .enc_ccw = KEY(MOD_LCTRL, KEY_MINUS, "Zoom-"),
        .enc_press = KEY(MOD_LCTRL, KEY_0, "100%"),
        .enc_label = "Gira:zoom Clic:100%",
    },
    {
        .name = "Codigo",
        .keys = {
            KEY(MOD_LCTRL | MOD_LSHIFT, KEY_P, "Cmds"),    /* paleta de comandos do VS Code */
            KEY(MOD_LCTRL, KEY_J, "Term"),                 /* mostra/oculta o painel */
            KEY(0, KEY_F5, "Run"),
            KEY(MOD_LCTRL, KEY_D, "+Sel"),
            KEY(MOD_LCTRL | MOD_LSHIFT, KEY_F, "Busca"),
            KEY(0, KEY_F12, "Def"),
            MACRO(s_git_status, "git"),
            NEXT_PROFILE,
        },
        .enc_cw = KEY(MOD_LCTRL, KEY_PAGEDOWN, "Aba>"),
        .enc_ccw = KEY(MOD_LCTRL, KEY_PAGEUP, "<Aba"),
        .enc_press = KEY(MOD_LCTRL, KEY_S, "Salva"),
        .enc_label = "Gira:abas Clic:salva",
    },
};
