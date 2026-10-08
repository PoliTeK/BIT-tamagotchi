#pragma once

#include "bsp.h"

// Crea le pagine della demo. Va chiamata con il lock di LVGL preso.
void demo_ui_create(void);

// Gestione dei tasti, da passare a bsp_buttons_init().
void demo_ui_on_button(bsp_button_t button, bsp_button_event_t event, void *ctx);
