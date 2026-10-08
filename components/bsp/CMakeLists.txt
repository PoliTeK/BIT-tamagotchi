idf_component_register(SRCS "bsp_display.c" "bsp_power.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_lcd esp_driver_gpio esp_driver_spi esp_driver_i2c
                       PRIV_REQUIRES esp_driver_ledc esp_adc)
