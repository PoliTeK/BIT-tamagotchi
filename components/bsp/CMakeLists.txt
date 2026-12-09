# Un solo file di pannello per scheda, scelto in menuconfig (BIT - scheda)
set(srcs "bsp_display.c" "bsp_power.c")
if(CONFIG_BIT_BOARD_AMOLED_132)
    list(APPEND srcs "bsp_panel_co5300.c")
else()
    list(APPEND srcs "bsp_panel_st7789.c")
endif()

idf_component_register(SRCS ${srcs}
                       INCLUDE_DIRS "include"
                       REQUIRES esp_lcd esp_driver_gpio esp_driver_spi esp_driver_i2c
                       PRIV_REQUIRES esp_driver_ledc esp_adc)
