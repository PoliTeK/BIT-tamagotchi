// Pannello AMOLED CO5300 466x466 rotondo su QSPI (ESP32-C6-Touch-AMOLED-1.32).
// Il CO5300 parla lo stesso protocollo dell'SH8601, quindi si usa il driver esp_lcd_sh8601
// con i comandi di inizializzazione della demo Waveshare.

#include "esp_check.h"
#include "esp_lcd_sh8601.h"

#include "bsp_priv.h"
#include "board_pins.h"

#define CMD_BRIGHTNESS 0x51
#define CMD_MADCTL     0x36
#define MADCTL_ROT180  0xC0  // immagine ruotata di 180 gradi, come nella demo Waveshare

static const char *TAG = "bsp_co5300";

static esp_lcd_panel_io_handle_t s_io;

static const sh8601_lcd_init_cmd_t INIT_CMDS[] = {
    {0xFE, (uint8_t[]){0x00}, 1, 0},
    {0xC4, (uint8_t[]){0x80}, 1, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0},  // 16 bit per pixel
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0x53, (uint8_t[]){0x20}, 1, 0},
    {0x51, (uint8_t[]){0x00}, 1, 0},  // luminosità a zero finché non si accende
    {0x63, (uint8_t[]){0xFF}, 1, 0},
    {CMD_MADCTL, (uint8_t[]){MADCTL_ROT180}, 1, 0},
    {0x2A, (uint8_t[]){0x00, 0x06, 0x01, 0xD7}, 4, 0},
    {0x2B, (uint8_t[]){0x00, 0x00, 0x01, 0xD1}, 4, 0},
    {0x11, (uint8_t[]){0x00}, 0, 100},
    {0x29, (uint8_t[]){0x00}, 0, 0},
};

// In QSPI il comando va nel secondo byte di una parola a 32 bit, con 0x02 come codice di scrittura
static void send(uint8_t cmd, uint8_t value)
{
    esp_lcd_panel_io_tx_param(s_io, (0x02 << 24) | (cmd << 8), &value, 1);
}

void bsp_panel_set_brightness(uint8_t percent)
{
    send(CMD_BRIGHTNESS, percent * 255 / 100);
}

esp_err_t bsp_panel_init(esp_lcd_panel_io_handle_t *io, esp_lcd_panel_handle_t *panel)
{
    const spi_bus_config_t bus = SH8601_PANEL_BUS_QSPI_CONFIG(LCD_PIN_SCLK, LCD_PIN_D0, LCD_PIN_D1, LCD_PIN_D2,
                                                              LCD_PIN_D3,
                                                              LCD_H_RES * LCD_DRAW_BUF_LINES * sizeof(uint16_t));
    ESP_RETURN_ON_ERROR(spi_bus_initialize(LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "bus QSPI");

    esp_lcd_panel_io_spi_config_t io_cfg = SH8601_PANEL_IO_QSPI_CONFIG(LCD_PIN_CS, NULL, NULL);
    io_cfg.pclk_hz = LCD_PIXEL_CLK_HZ;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_cfg, io), TAG,
                        "IO del pannello");
    s_io = *io;

    sh8601_vendor_config_t vendor = {
        .init_cmds = INIT_CMDS,
        .init_cmds_size = sizeof(INIT_CMDS) / sizeof(INIT_CMDS[0]),
        .flags.use_qspi_interface = 1,
    };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = LCD_PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = &vendor,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_sh8601(*io, &panel_cfg, panel), TAG, "CO5300");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(*panel), TAG, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(*panel), TAG, "init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(*panel, LCD_GAP_X, LCD_GAP_Y), TAG, "offset");
    return esp_lcd_panel_disp_on_off(*panel, true);
}

// Il CO5300 accetta solo aree che iniziano su coordinate pari e hanno larghezza e altezza pari.
static void rounder_cb(lv_event_t *e)
{
    lv_area_t *area = lv_event_get_param(e);
    area->x1 &= ~1;
    area->y1 &= ~1;
    area->x2 |= 1;
    area->y2 |= 1;
}

void bsp_panel_lvgl_ready(lv_display_t *disp)
{
    lv_display_add_event_cb(disp, rounder_cb, LV_EVENT_INVALIDATE_AREA, NULL);
    // Registrando il display, esp_lvgl_port chiama esp_lcd_panel_mirror(false, false), che azzera solo
    // uno dei due bit di ribaltamento e lascia l'immagine specchiata: si rimette la rotazione giusta.
    send(CMD_MADCTL, MADCTL_ROT180);
}
