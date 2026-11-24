// Pinout delle schede supportate, scelte con menuconfig (BIT - scheda).
// Fonti: demo ufficiali Waveshare
//   ESP32-C6-Touch-LCD-1.69:    ESP-IDF/03_lvgl_example_v9/components/esp_bsp/bsp_*.h
//   ESP32-C6-Touch-AMOLED-1.32: github.com/waveshareteam/ESP32-C6-Touch-AMOLED-1.32, Example/ESP-IDF/*/main/user_config.h
#pragma once

#include "sdkconfig.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"

#if CONFIG_BIT_BOARD_AMOLED_132

// AMOLED CO5300 466x466 rotondo su QSPI (driver compatibile: sh8601), senza retroilluminazione:
// la luminosità si regola con un comando al pannello.
#define BOARD_NAME        "ESP32-C6-Touch-AMOLED-1.32"
#define LCD_SPI_HOST      SPI2_HOST
#define LCD_PIN_SCLK      GPIO_NUM_18
#define LCD_PIN_D0        GPIO_NUM_19
#define LCD_PIN_D1        GPIO_NUM_20
#define LCD_PIN_D2        GPIO_NUM_10
#define LCD_PIN_D3        GPIO_NUM_11
#define LCD_PIN_CS        GPIO_NUM_22
#define LCD_PIN_RST       GPIO_NUM_21
#define LCD_PIXEL_CLK_HZ  (40 * 1000 * 1000)
#define LCD_H_RES         466
#define LCD_V_RES         466
#define LCD_GAP_X         6   // il pannello parte dalla colonna 6 del controller
#define LCD_GAP_Y         0
#define LCD_ROUND         1

// Touch CST820, compatibile con il driver CST816S; le coordinate arrivano ribaltate
#define TOUCH_PIN_INT     GPIO_NUM_NC
#define TOUCH_PIN_RST     GPIO_NUM_NC
#define TOUCH_MIRROR_X    1
#define TOUCH_MIRROR_Y    1

#define BTN_PWR_PIN       GPIO_NUM_1
#define BTN_BOOT_PIN      GPIO_NUM_9
#define BAT_EN_PIN        GPIO_NUM_2

// Codec audio ES8311 su I2S (demo Waveshare 05_Audio_Test, codec_board/board_cfg.txt: C6_AMOLED_1_32)
#define I2S_PIN_MCLK      GPIO_NUM_15
#define I2S_PIN_BCLK      GPIO_NUM_3
#define I2S_PIN_WS        GPIO_NUM_5
#define I2S_PIN_DIN       GPIO_NUM_4   // dal microfono (ADC del codec) verso l'ESP32
#define I2S_PIN_DOUT      GPIO_NUM_6   // dall'ESP32 verso lo speaker (DAC del codec)
#define I2S_PIN_PA        GPIO_NUM_23  // accensione dell'amplificatore dello speaker

#else  // CONFIG_BIT_BOARD_LCD_169

// LCD ST7789V2 240x280 su SPI
#define BOARD_NAME        "ESP32-C6-Touch-LCD-1.69"
#define LCD_SPI_HOST      SPI2_HOST
#define LCD_PIN_SCLK      GPIO_NUM_1
#define LCD_PIN_MOSI      GPIO_NUM_2
#define LCD_PIN_DC        GPIO_NUM_3
#define LCD_PIN_RST       GPIO_NUM_4
#define LCD_PIN_CS        GPIO_NUM_5
#define LCD_PIN_BL        GPIO_NUM_6
#define LCD_PIXEL_CLK_HZ  (40 * 1000 * 1000)
#define LCD_H_RES         240
#define LCD_V_RES         280
#define LCD_GAP_X         0   // il pannello da 280 righe è centrato in un controller da 320:
#define LCD_GAP_Y         20  // in verticale le prime 20 righe vanno saltate
#define LCD_ROUND         0

// Touch CST816T
#define TOUCH_PIN_INT     GPIO_NUM_11
#define TOUCH_PIN_RST     GPIO_NUM_NC
#define TOUCH_MIRROR_X    0
#define TOUCH_MIRROR_Y    0

// Pulsanti, attivi bassi. Da verificare sulla scheda quale dei due è il tasto laterale (probabilmente PWR).
#define BTN_PWR_PIN       GPIO_NUM_18
#define BTN_BOOT_PIN      GPIO_NUM_9

// Alimentazione: deve restare alto per non spegnersi quando si va a batteria
#define BAT_EN_PIN        GPIO_NUM_15

// Codec audio ES8311 su I2S (fase F5). Nella demo l'amplificatore NS4150B non ha un GPIO di abilitazione.
#define I2S_PIN_MCLK      GPIO_NUM_19
#define I2S_PIN_BCLK      GPIO_NUM_20
#define I2S_PIN_DIN       GPIO_NUM_21  // dal microfono (ADC del codec) verso l'ESP32
#define I2S_PIN_WS        GPIO_NUM_22
#define I2S_PIN_DOUT      GPIO_NUM_23  // dall'ESP32 verso lo speaker (DAC del codec)
#define I2S_PIN_PA        GPIO_NUM_NC

#endif

// Comuni alle due schede

// Righe dei due buffer di disegno di LVGL (parziali: non c'è PSRAM per un framebuffer intero)
#define LCD_DRAW_BUF_LINES 40

// Bus I2C condiviso: touch, codec ES8311 (e su LCD-1.69 anche IMU e RTC)
#define I2C_PORT          0
#define I2C_PIN_SDA       GPIO_NUM_8
#define I2C_PIN_SCL       GPIO_NUM_7

// Tensione della batteria su ADC1 canale 0 (GPIO0), dietro un partitore 1:3
#define BAT_ADC_UNIT      ADC_UNIT_1
#define BAT_ADC_CHANNEL   ADC_CHANNEL_0
#define BAT_ADC_DIVIDER   3
