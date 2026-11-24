// BIT-tamagotchi: all'avvio parte l'interfaccia del designer: round_ui.c sul display rotondo,
// proto_ui.c (il primo prototipo Figma) sulla vecchia scheda LCD.
// Tenendo premuto BOOT si passa alle pagine dei test hardware della fase F0 (demo_ui.c) e viceversa.

#include "esp_log.h"

#include "bsp.h"
#include "bit_audio.h"
#include "board_pins.h"
#include "demo_ui.h"

#if LCD_ROUND
#include "round_ui.h"
#define ui_create    round_ui_create
#define ui_restart   round_ui_restart
#define ui_on_button round_ui_on_button
#else
#include "proto_ui.h"
#define ui_create    proto_ui_create
#define ui_restart   proto_ui_restart
#define ui_on_button proto_ui_on_button
#endif

static const char *TAG = "bit";

static bool s_test_pages;

static void on_button(bsp_button_t button, bsp_button_event_t event, void *ctx)
{
    // Lo spegnimento con PWR tenuto premuto vale ovunque
    if (s_test_pages || (button == BSP_BUTTON_PWR && event == BSP_BUTTON_LONG_PRESS)) {
        if (!(button == BSP_BUTTON_BOOT && event == BSP_BUTTON_LONG_PRESS)) {
            demo_ui_on_button(button, event, ctx);
            return;
        }
    }
    if (!bsp_lock(100)) {
        return;
    }
    if (button == BSP_BUTTON_BOOT && event == BSP_BUTTON_LONG_PRESS) {
        s_test_pages = !s_test_pages;
        if (s_test_pages) {
            demo_ui_show();
        } else {
            ui_restart();
        }
        ESP_LOGI(TAG, "%s", s_test_pages ? "pagine dei test" : "prototipo");
    } else {
        ui_on_button(button, event);
    }
    bsp_unlock();
}

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());
    bit_audio_selftest();
    if (bit_audio_init() != ESP_OK) {
        ESP_LOGE(TAG, "audio non disponibile: l'accordatore non reagirà al suono");
    }

    if (bsp_lock(0)) {
        demo_ui_create();
        ui_create();
        bsp_unlock();
    }
#if !LCD_ROUND
    bsp_backlight_set(80);  // sul display rotondo la luminosità è quella salvata (Impostazioni > Luce)
#endif
    ESP_ERROR_CHECK(bsp_buttons_init(on_button, NULL));
    ESP_LOGI(TAG, "avviato");
}
