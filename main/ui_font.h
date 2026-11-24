// Font Pixel Operator (lo stesso delle tavole) per i testi scritti dal firmware: dialoghi, riepiloghi,
// numeri. È un TrueType disegnato al volo da LVGL (tiny_ttf), alle dimensioni che servono.
#pragma once

#include "lvgl.h"

typedef enum {
    UI_FONT_SMALL,   // note e righe secondarie
    UI_FONT_TEXT,    // come i testi delle tavole (finestra di dialogo)
    UI_FONT_BIG,     // numeri grandi
    UI_FONT_COUNT,
} ui_font_t;

const lv_font_t *ui_font(ui_font_t size);

// Etichetta arancione (il colore dell'interfaccia lo applica il display) con il font indicato.
lv_obj_t *ui_label(lv_obj_t *parent, ui_font_t size);
