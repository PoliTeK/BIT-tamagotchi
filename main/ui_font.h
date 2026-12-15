// Font del designer per i testi scritti dal firmware, disegnati al volo da LVGL (tiny_ttf):
// - 8-bit Arcade In a 15 pt per titoli e pulsanti;
// - Pixel Operator a 8 pt per i testi comuni.
// Le tavole sono a 300 dpi: 1 pt = 300/72 px, quindi 15 pt = 62 px e 8 pt = 33 px.
#pragma once

#include "lvgl.h"

typedef enum {
    UI_FONT_TEXT,    // Pixel Operator 8 pt: testi comuni
    UI_FONT_TITLE,   // 8-bit Arcade In 15 pt: titoli, pulsanti, numeri grandi
    UI_FONT_BUTTON,  // 8-bit Arcade In 13 pt: scritte lunghe nei pulsanti larghi (COSMETICI)
    UI_FONT_COUNT,
} ui_font_t;

const lv_font_t *ui_font(ui_font_t font);

// Etichetta arancione (il colore dell'interfaccia lo applica il display) con il font indicato.
lv_obj_t *ui_label(lv_obj_t *parent, ui_font_t font);
