#pragma once

#include "bsp.h"

// Pagine dei test hardware (fase F0), su una schermata propria.
// Le funzioni vanno chiamate con il lock di LVGL preso.
void demo_ui_create(void);
void demo_ui_show(void);

// Gestione dei tasti quando sono visibili le pagine dei test.
void demo_ui_on_button(bsp_button_t button, bsp_button_event_t event, void *ctx);
