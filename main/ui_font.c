// Font Pixel Operator con tiny_ttf (vedi ui_font.h). Il file TTF è incluso nel firmware (EMBED_FILES).
#include "ui_font.h"

#include "round_layout.h"

extern const uint8_t pixel_ttf_start[] asm("_binary_PixelOperator_ttf_start");
extern const uint8_t pixel_ttf_end[] asm("_binary_PixelOperator_ttf_end");

#define TEXT_COLOR 0xF48100  // arancione delle grafiche

// Pixel Operator è disegnato su una griglia di 16 px: le dimensioni multiple di 8 restano nitide
static const int32_t SIZES[UI_FONT_COUNT] = {24, DIALOG_FONT_PX / 8 * 8, 48};
static lv_font_t *s_fonts[UI_FONT_COUNT];

const lv_font_t *ui_font(ui_font_t size)
{
    if (!s_fonts[size]) {
        s_fonts[size] = lv_tiny_ttf_create_data(pixel_ttf_start, pixel_ttf_end - pixel_ttf_start, SIZES[size]);
    }
    return s_fonts[size] ? s_fonts[size] : LV_FONT_DEFAULT;
}

lv_obj_t *ui_label(lv_obj_t *parent, ui_font_t size)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, ui_font(size), 0);
    lv_obj_set_style_text_color(l, lv_color_hex(TEXT_COLOR), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    return l;
}
