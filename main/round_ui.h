#pragma once

#include "bsp.h"

// Interfaccia del designer per il display rotondo 466x466 (assets/interfacce.svg).
// Le funzioni vanno chiamate con il lock di LVGL preso.
void round_ui_create(void);

// Riparte dall'animazione del logo e mostra l'interfaccia.
void round_ui_restart(void);

void round_ui_on_button(bsp_button_t button, bsp_button_event_t event);
