# bit_core.c è C puro (si prova anche sul PC, vedi test/host); bit_store.c usa NVS ed esp_timer.
idf_component_register(SRCS "bit_core.c" "bit_store.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES nvs_flash esp_timer esp_rom esp_hw_support esp_system)
