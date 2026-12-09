idf_component_register(SRCS "bit_audio.c"
                       INCLUDE_DIRS "include"
                       REQUIRES pitch bit_core
                       PRIV_REQUIRES bsp esp_driver_i2s esp_timer)
