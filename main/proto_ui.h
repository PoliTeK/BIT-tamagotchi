#pragma once

#include "bsp.h"

// Prototipo del designer (file Figma "Bit"): avvio con logo, tre pop-up INFO, scelta del colore.
// Le funzioni vanno chiamate con il lock di LVGL preso.
void proto_ui_create(void);

// Riparte dall'animazione del logo e mostra la schermata del prototipo.
void proto_ui_restart(void);

void proto_ui_on_button(bsp_button_t button, bsp_button_event_t event);
