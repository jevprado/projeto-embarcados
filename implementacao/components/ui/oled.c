#include "oled.h"

#include <string.h>
#include "board_pins.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_log.h"
#include "font5x7.h"

static const char *TAG = "oled";

#define I2C_SPEED_HZ 400000

static esp_lcd_panel_handle_t s_panel;
static bool s_ok;
/* Formato de página do SSD1306: byte = 8 pixels verticais, bit 0 em cima */
static uint8_t s_fb[OLED_ROWS * OLED_WIDTH];

esp_err_t oled_init(void)
{
    i2c_master_bus_handle_t bus;
    const i2c_master_bus_config_t bus_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &bus), TAG, "barramento I2C");

    /* Confere se há alguém no endereço antes de configurar o painel */
    ESP_RETURN_ON_ERROR(i2c_master_probe(bus, CONFIG_DECKMACRO_OLED_I2C_ADDR, 50), TAG,
                        "OLED não respondeu no endereço 0x%02X", CONFIG_DECKMACRO_OLED_I2C_ADDR);

    esp_lcd_panel_io_handle_t io;
    const esp_lcd_panel_io_i2c_config_t io_cfg = {
        .dev_addr = CONFIG_DECKMACRO_OLED_I2C_ADDR,
        .scl_speed_hz = I2C_SPEED_HZ,
        .control_phase_bytes = 1,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .dc_bit_offset = 6,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(bus, &io_cfg, &io), TAG, "panel io");

    esp_lcd_panel_ssd1306_config_t ssd_cfg = { .height = OLED_HEIGHT };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .bits_per_pixel = 1,
        .reset_gpio_num = -1,
        .vendor_config = &ssd_cfg,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ssd1306(io, &panel_cfg, &s_panel), TAG, "painel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(s_panel), TAG, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_panel), TAG, "init");
#if CONFIG_DECKMACRO_OLED_ROTATE_180
    esp_lcd_panel_mirror(s_panel, true, true);
#endif
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel, true), TAG, "ligar");

    s_ok = true;
    oled_clear();
    return oled_flush();
}

bool oled_ok(void)
{
    return s_ok;
}

void oled_clear(void)
{
    memset(s_fb, 0, sizeof(s_fb));
}

static const uint8_t *glyph(char c)
{
    if (c < FONT_FIRST || c > FONT_LAST) {
        c = '?';
    }
    return g_font5x7[c - FONT_FIRST];
}

void oled_text(int x, int row, const char *s)
{
    if (row < 0 || row >= OLED_ROWS) {
        return;
    }
    uint8_t *line = &s_fb[row * OLED_WIDTH];
    for (; *s && x + FONT_WIDTH <= OLED_WIDTH; s++, x += FONT_CELL) {
        memcpy(&line[x], glyph(*s), FONT_WIDTH);
    }
}

void oled_text_inverted_row(int row, const char *s)
{
    if (row < 0 || row >= OLED_ROWS) {
        return;
    }
    uint8_t *line = &s_fb[row * OLED_WIDTH];
    memset(line, 0, OLED_WIDTH);
    oled_text(1, row, s);
    for (int x = 0; x < OLED_WIDTH; x++) {
        line[x] = ~line[x];
    }
}

static void set_pixel(int x, int y)
{
    if (x >= 0 && x < OLED_WIDTH && y >= 0 && y < OLED_HEIGHT) {
        s_fb[(y / 8) * OLED_WIDTH + x] |= 1u << (y % 8);
    }
}

void oled_text_2x(int x, int y, const char *s)
{
    for (; *s; s++, x += FONT_CELL * 2) {
        const uint8_t *g = glyph(*s);
        for (int col = 0; col < FONT_WIDTH; col++) {
            for (int bit = 0; bit < 8; bit++) {
                if (g[col] & (1u << bit)) {
                    set_pixel(x + col * 2, y + bit * 2);
                    set_pixel(x + col * 2 + 1, y + bit * 2);
                    set_pixel(x + col * 2, y + bit * 2 + 1);
                    set_pixel(x + col * 2 + 1, y + bit * 2 + 1);
                }
            }
        }
    }
}

void oled_hline(int y)
{
    for (int x = 0; x < OLED_WIDTH; x++) {
        set_pixel(x, y);
    }
}

esp_err_t oled_flush(void)
{
    if (!s_ok) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_lcd_panel_draw_bitmap(s_panel, 0, 0, OLED_WIDTH, OLED_HEIGHT, s_fb);
}

esp_err_t oled_power(bool on)
{
    if (!s_ok) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_lcd_panel_disp_on_off(s_panel, on);
}
