// Funzioni interne al componente bsp.
#pragma once

#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "driver/i2c_master.h"
#include "lvgl.h"

esp_err_t bsp_display_init(void);
esp_err_t bsp_power_init(void);

// Implementate da un solo file per scheda: bsp_panel_st7789.c oppure bsp_panel_co5300.c
esp_err_t bsp_panel_init(esp_lcd_panel_io_handle_t *io, esp_lcd_panel_handle_t *panel);
void bsp_panel_set_brightness(uint8_t percent);
// Chiamata dopo la creazione del display LVGL, per le esigenze del pannello (es. aree allineate)
void bsp_panel_lvgl_ready(lv_display_t *disp);
