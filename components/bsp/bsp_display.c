// Parte comune a tutte le schede: touch, LVGL (tramite esp_lvgl_port) e luminosità.
// Il pannello vero e proprio è in bsp_panel_st7789.c o bsp_panel_co5300.c, scelto da menuconfig.

#include "esp_check.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_cst816s.h"
#include "esp_lvgl_port.h"
#include "driver/i2c_master.h"

#include "bsp.h"
#include "bsp_priv.h"
#include "board_pins.h"

static const char *TAG = "bsp_display";

static i2c_master_bus_handle_t s_i2c;
static esp_lcd_panel_io_handle_t s_lcd_io;
static esp_lcd_panel_handle_t s_panel;
static esp_lcd_touch_handle_t s_touch;
static lv_display_t *s_disp;
static uint8_t s_brightness;
static uint32_t s_accent;  // 0 = arancione originale

void bsp_backlight_set(uint8_t percent)
{
    if (percent > 100) {
        percent = 100;
    }
    s_brightness = percent;
    bsp_panel_set_brightness(percent);
}

void bsp_display_power(bool on)
{
    if (on) {
        esp_lcd_panel_disp_on_off(s_panel, true);
        bsp_panel_set_brightness(s_brightness);
    } else {
        bsp_panel_set_brightness(0);
        esp_lcd_panel_disp_on_off(s_panel, false);
    }
}

uint8_t bsp_backlight_get(void)
{
    return s_brightness;
}

// Prima di ogni invio al pannello: l'arancione dell'interfaccia diventa il colore scelto.
// L'arancione delle grafiche (0xF48100) ha il blu a zero e il verde a circa metà del rosso, come le sue
// sfumature verso il nero; il Bit (0xFF8921) e le macchie colorate dell'accordatore non lo sono.
// Il buffer è ancora in RGB565 nativo (lo scambio dei byte lo fa esp_lvgl_port subito dopo).
static void flush_start_cb(lv_event_t *e)
{
    if (!s_accent) {
        return;
    }
    const uint32_t nr = (s_accent >> 16) & 0xFF, ng = (s_accent >> 8) & 0xFF, nb = s_accent & 0xFF;
    lv_display_t *disp = lv_event_get_current_target(e);
    const lv_area_t *area = lv_event_get_param(e);
    uint16_t *px = (uint16_t *)lv_display_get_buf_active(disp)->data;
    const uint32_t n = lv_area_get_size(area);
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t c = px[i];
        const uint32_t r = c >> 11, g = (c >> 5) & 0x3F;
        // verde (6 bit) tra 0,42 e 0,64 volte il doppio del rosso (5 bit), cioè g/r da 0,84 a 1,28
        if ((c & 0x1F) || r < 2 || g * 100 < r * 84 || g * 100 > r * 128) {
            continue;
        }
        const uint32_t a = r > 30 ? 30 : r;  // intensità rispetto all'arancione pieno (r = 30)
        px[i] = (uint16_t)((((nr * a / 30) >> 3) << 11) | (((ng * a / 30) >> 2) << 5) | ((nb * a / 30) >> 3));
    }
}

void bsp_display_set_accent(uint32_t rgb)
{
    s_accent = rgb;
}

static esp_err_t touch_init(void)
{
    const i2c_master_bus_config_t bus = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_PORT,
        .scl_io_num = I2C_PIN_SCL,
        .sda_io_num = I2C_PIN_SDA,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus, &s_i2c), TAG, "bus I2C");

    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG();
    io_cfg.scl_speed_hz = 400 * 1000;
    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c, &io_cfg, &io), TAG, "IO del touch");

    const esp_lcd_touch_config_t tp_cfg = {
        .x_max = LCD_H_RES,
        .y_max = LCD_V_RES,
        .rst_gpio_num = TOUCH_PIN_RST,
        .int_gpio_num = TOUCH_PIN_INT,
        .flags = {
            .mirror_x = TOUCH_MIRROR_X,
            .mirror_y = TOUCH_MIRROR_Y,
        },
    };
    return esp_lcd_touch_new_i2c_cst816s(io, &tp_cfg, &s_touch);
}

static esp_err_t lvgl_init(void)
{
    lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    port_cfg.task_stack = 10 * 1024;
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port_cfg), TAG, "LVGL");

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = s_lcd_io,
        .panel_handle = s_panel,
        .buffer_size = LCD_H_RES * LCD_DRAW_BUF_LINES,
        .double_buffer = true,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,  // i pannelli vogliono prima il byte alto
        },
    };
    s_disp = lvgl_port_add_disp(&disp_cfg);
    ESP_RETURN_ON_FALSE(s_disp, ESP_FAIL, TAG, "display LVGL");
    bsp_panel_lvgl_ready(s_disp);
    lv_display_add_event_cb(s_disp, flush_start_cb, LV_EVENT_FLUSH_START, NULL);

    const lvgl_port_touch_cfg_t touch_cfg = {
        .disp = s_disp,
        .handle = s_touch,
    };
    ESP_RETURN_ON_FALSE(lvgl_port_add_touch(&touch_cfg), ESP_FAIL, TAG, "touch LVGL");
    return ESP_OK;
}

esp_err_t bsp_display_init(void)
{
    ESP_RETURN_ON_ERROR(bsp_panel_init(&s_lcd_io, &s_panel), TAG, "pannello");
    ESP_RETURN_ON_ERROR(touch_init(), TAG, "touch");
    ESP_RETURN_ON_ERROR(lvgl_init(), TAG, "LVGL");
    ESP_LOGI(TAG, "%s: display %dx%d pronto", BOARD_NAME, LCD_H_RES, LCD_V_RES);
    return ESP_OK;
}

i2c_master_bus_handle_t bsp_i2c_bus(void)
{
    return s_i2c;
}

lv_display_t *bsp_display(void)
{
    return s_disp;
}

bool bsp_lock(uint32_t timeout_ms)
{
    return lvgl_port_lock(timeout_ms);
}

void bsp_unlock(void)
{
    lvgl_port_unlock();
}
