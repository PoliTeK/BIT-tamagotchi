// Pinout Waveshare ESP32-C6-Touch-LCD-1.69
// (fonte: demo ufficiale Waveshare, ESP-IDF/03_lvgl_example_v9/components/esp_bsp/bsp_*.h)
#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

// LCD ST7789V2 240x280 su SPI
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

// Bus I2C condiviso: touch CST816T, IMU QMI8658, RTC PCF85063, codec ES8311
#define I2C_PORT          0
#define I2C_PIN_SDA       GPIO_NUM_8
#define I2C_PIN_SCL       GPIO_NUM_7
#define TOUCH_PIN_INT     GPIO_NUM_11
#define TOUCH_PIN_RST     GPIO_NUM_NC

// Alimentazione: deve restare alto per non spegnersi quando si va a batteria
#define BAT_EN_PIN        GPIO_NUM_15

// Tensione della batteria su ADC1 canale 0 (GPIO0), dietro un partitore 1:3
#define BAT_ADC_UNIT      ADC_UNIT_1
#define BAT_ADC_CHANNEL   ADC_CHANNEL_0
#define BAT_ADC_DIVIDER   3

// Pulsanti, attivi bassi. Da verificare sulla scheda quale dei due è il tasto laterale (probabilmente PWR).
#define BTN_PWR_PIN       GPIO_NUM_18
#define BTN_BOOT_PIN      GPIO_NUM_9

// Codec audio ES8311 su I2S (fase F5). Nella demo l'amplificatore NS4150B non ha un GPIO di abilitazione.
#define I2S_PIN_MCLK      GPIO_NUM_19
#define I2S_PIN_BCLK      GPIO_NUM_20
#define I2S_PIN_DIN       GPIO_NUM_21  // dal microfono (ADC del codec) verso l'ESP32
#define I2S_PIN_WS        GPIO_NUM_22
#define I2S_PIN_DOUT      GPIO_NUM_23  // dall'ESP32 verso lo speaker (DAC del codec)
