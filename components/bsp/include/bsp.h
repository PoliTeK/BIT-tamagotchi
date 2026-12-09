// Board support: tutto quello che dipende dalla scheda (AMOLED 1.32 rotonda o LCD 1.69, scelta in menuconfig).
// Il resto del firmware usa solo queste funzioni e LVGL.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "driver/i2c_master.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BSP_BUTTON_PWR,   // tasto laterale
    BSP_BUTTON_BOOT,  // tasto BOOT
} bsp_button_t;

typedef enum {
    BSP_BUTTON_CLICK,
    BSP_BUTTON_DOUBLE_CLICK,
    BSP_BUTTON_LONG_PRESS,
} bsp_button_event_t;

// Chiamata dal task dei pulsanti: per toccare LVGL serve bsp_lock().
typedef void (*bsp_button_cb_t)(bsp_button_t button, bsp_button_event_t event, void *ctx);

// Alimentazione, I2C, display, touch e LVGL. Da chiamare una volta all'avvio.
esp_err_t bsp_init(void);

// LVGL gira in un suo task: ogni accesso da altri task va protetto.
bool bsp_lock(uint32_t timeout_ms);
void bsp_unlock(void);

lv_display_t *bsp_display(void);

// Bus I2C condiviso (touch, codec audio, sensori), pronto dopo bsp_init().
i2c_master_bus_handle_t bsp_i2c_bus(void);

// Colore dell'interfaccia: mentre si disegna, l'arancione delle grafiche (e le sue sfumature verso il nero)
// diventa rgb (0xRRGGBB). Con 0 l'interfaccia resta arancione. Il Bit e gli altri colori non cambiano.
void bsp_display_set_accent(uint32_t rgb);

void bsp_backlight_set(uint8_t percent);
// Schermo spento (nero e pannello in standby) o di nuovo acceso con la luminosità di prima.
void bsp_display_power(bool on);
uint8_t bsp_backlight_get(void);

// Tensione della batteria in millivolt, -1 se l'ADC non è calibrato.
int bsp_battery_mv(void);

esp_err_t bsp_buttons_init(bsp_button_cb_t cb, void *ctx);

// Spegne la scheda quando è alimentata a batteria; via USB resta accesa.
void bsp_power_off(void);

// Spegnimento "simulato": schermo spento e deep sleep, con l'alimentazione da batteria ancora accesa.
// Il timer RTC continua a contare; un clic su PWR riaccende la scheda (riparte da capo, come un reset).
// Va chiamata dal task dei pulsanti o da un altro task (aspetta che PWR sia rilasciato). Non ritorna.
void bsp_deep_sleep(void);

#ifdef __cplusplus
}
#endif
