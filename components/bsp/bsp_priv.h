// Funzioni interne al componente bsp.
#pragma once

#include "esp_err.h"
#include "driver/i2c_master.h"

esp_err_t bsp_display_init(void);
esp_err_t bsp_power_init(void);

// Bus I2C condiviso, creato da bsp_display_init(): servirà a RTC, IMU e codec.
i2c_master_bus_handle_t bsp_i2c_bus(void);
