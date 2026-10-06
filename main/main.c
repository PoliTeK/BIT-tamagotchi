// BIT-tamagotchi - primo test: riproduce in loop l'animazione di assets/BIT_arancione.mp4
// (frame pre-convertiti in main/bit_frames.h da tools/mp4_to_frames.py).

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

#include "board_pins.h"
#include "bit_frames.h"

#define SCALE   3                       // 64x64 -> 192x192, pixel netti per la pixel-art
#define OUT_W   (BIT_W * SCALE)
#define OUT_H   (BIT_H * SCALE)
#define OUT_X   ((LCD_H_RES - OUT_W) / 2)
#define OUT_Y   ((LCD_V_RES - OUT_H) / 2)

static const char *TAG = "bit";

// Segnala che il DMA ha finito di inviare il buffer al display, quindi lo si può riscrivere.
static SemaphoreHandle_t s_flush_done;

static bool on_color_trans_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *edata, void *ctx)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_flush_done, &woken);
    return woken == pdTRUE;
}

static void power_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << BAT_EN_PIN) | (1ULL << LCD_PIN_BL),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
    gpio_set_level(BAT_EN_PIN, 1);
    gpio_set_level(LCD_PIN_BL, 0);  // backlight spento finché il display non è pronto
}

static esp_lcd_panel_handle_t display_init(size_t max_transfer_sz)
{
    spi_bus_config_t bus = {
        .sclk_io_num = LCD_PIN_SCLK,
        .mosi_io_num = LCD_PIN_MOSI,
        .miso_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = max_transfer_sz,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = LCD_PIN_CS,
        .dc_gpio_num = LCD_PIN_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_PIXEL_CLK_HZ,
        .trans_queue_depth = 10,
        .on_color_trans_done = on_color_trans_done,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_cfg, &io));

    esp_lcd_panel_handle_t panel;
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = LCD_PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_cfg, &panel));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));  // pannello IPS
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, LCD_GAP_X, LCD_GAP_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
    return panel;
}

// Invia il buffer al display e aspetta che il DMA abbia finito.
static void draw(esp_lcd_panel_handle_t panel, int x, int y, int w, int h, const uint16_t *buf)
{
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, x, y, x + w, y + h, buf));
    xSemaphoreTake(s_flush_done, portMAX_DELAY);
}

static void clear_screen(esp_lcd_panel_handle_t panel, uint16_t *buf, size_t buf_px, uint16_t color)
{
    const int rows = buf_px / LCD_H_RES;
    for (size_t i = 0; i < (size_t)rows * LCD_H_RES; i++) {
        buf[i] = color;
    }
    for (int y = 0; y < LCD_V_RES; y += rows) {
        int h = (y + rows > LCD_V_RES) ? LCD_V_RES - y : rows;
        draw(panel, 0, y, LCD_H_RES, h, buf);
    }
}

// Ingrandimento nearest-neighbor: ogni pixel sorgente diventa un blocco SCALE x SCALE.
static void scale_frame(const uint16_t *src, uint16_t *dst)
{
    for (int y = 0; y < BIT_H; y++) {
        uint16_t *row = &dst[y * SCALE * OUT_W];
        for (int x = 0; x < BIT_W; x++) {
            uint16_t px = src[y * BIT_W + x];
            for (int s = 0; s < SCALE; s++) {
                row[x * SCALE + s] = px;
            }
        }
        for (int s = 1; s < SCALE; s++) {
            memcpy(&row[s * OUT_W], row, OUT_W * sizeof(uint16_t));
        }
    }
}

void app_main(void)
{
    const size_t buf_px = OUT_W * OUT_H;
    s_flush_done = xSemaphoreCreateBinary();

    power_init();
    esp_lcd_panel_handle_t panel = display_init(buf_px * sizeof(uint16_t));

    uint16_t *buf = heap_caps_malloc(buf_px * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    assert(buf);

    // Lo sfondo del display prende il colore del pixel in alto a sinistra del primo frame.
    clear_screen(panel, buf, buf_px, bit_frames[0][0]);
    gpio_set_level(LCD_PIN_BL, 1);
    ESP_LOGI(TAG, "LCD init ok, animazione %dx%d x%d -> %dx%d @ %d fps",
             BIT_W, BIT_H, SCALE, OUT_W, OUT_H, BIT_FPS);

    TickType_t last_wake = xTaskGetTickCount();
    for (int frame = 0;; frame = (frame + 1) % BIT_FRAMES) {
        scale_frame(bit_frames[frame], buf);
        draw(panel, OUT_X, OUT_Y, OUT_W, OUT_H, buf);
        ESP_LOGD(TAG, "frame %d", frame);
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000 / BIT_FPS));
    }
}
