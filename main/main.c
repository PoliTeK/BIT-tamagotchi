// BIT-tamagotchi - fase F0: demo hardware per verificare display, touch, tasti e batteria
// e per dare al designer un riferimento reale (griglia, area sicura, colori, dimensioni del Bit).

#include "esp_log.h"

#include "bsp.h"
#include "demo_ui.h"

static const char *TAG = "bit";

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());

    if (bsp_lock(0)) {
        demo_ui_create();
        bsp_unlock();
    }
    bsp_backlight_set(80);
    ESP_ERROR_CHECK(bsp_buttons_init(demo_ui_on_button, NULL));
    ESP_LOGI(TAG, "demo F0 avviata");
}
