// Pinout Waveshare ESP32-C6-Touch-LCD-1.69
// (fonte: demo ufficiale Waveshare, components/esp_bsp/bsp_*.h)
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
#define I2C_PIN_SDA       GPIO_NUM_8
#define I2C_PIN_SCL       GPIO_NUM_7
#define TOUCH_PIN_INT     GPIO_NUM_11

// Alimentazione: deve restare alto per non spegnersi quando si va a batteria
#define BAT_EN_PIN        GPIO_NUM_15
