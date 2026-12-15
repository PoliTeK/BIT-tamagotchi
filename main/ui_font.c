// Font del designer con tiny_ttf (vedi ui_font.h). I file TTF sono inclusi nel firmware (EMBED_FILES).
#include "ui_font.h"

#ifdef BIT_SIM
// Simulatore web (sim/): i TTF diventano array C durante la build
#include <stddef.h>
extern const uint8_t pixel_ttf_start[], arcade_ttf_start[];
extern const size_t pixel_ttf_size, arcade_ttf_size;
#define pixel_ttf_end  (pixel_ttf_start + pixel_ttf_size)
#define arcade_ttf_end (arcade_ttf_start + arcade_ttf_size)
#else
extern const uint8_t pixel_ttf_start[] asm("_binary_PixelOperator_ttf_start");
extern const uint8_t pixel_ttf_end[] asm("_binary_PixelOperator_ttf_end");
extern const uint8_t arcade_ttf_start[] asm("_binary_8_bit_Arcade_In_ttf_start");
extern const uint8_t arcade_ttf_end[] asm("_binary_8_bit_Arcade_In_ttf_end");
#endif

#define TEXT_COLOR 0xF48100      // arancione delle grafiche
#define PT_TO_PX(pt) ((pt) * 300 / 72)

static lv_font_t *s_fonts[UI_FONT_COUNT];

const lv_font_t *ui_font(ui_font_t font)
{
    if (!s_fonts[font]) {
        if (font == UI_FONT_TITLE || font == UI_FONT_BUTTON) {
            const int pt = font == UI_FONT_TITLE ? 15 : 13;
            s_fonts[font] = lv_tiny_ttf_create_data(arcade_ttf_start, arcade_ttf_end - arcade_ttf_start, PT_TO_PX(pt));
        } else {
            s_fonts[font] = lv_tiny_ttf_create_data(pixel_ttf_start, pixel_ttf_end - pixel_ttf_start, PT_TO_PX(8));
        }
    }
    return s_fonts[font] ? s_fonts[font] : LV_FONT_DEFAULT;
}

lv_obj_t *ui_label(lv_obj_t *parent, ui_font_t font)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, ui_font(font), 0);
    lv_obj_set_style_text_color(l, lv_color_hex(TEXT_COLOR), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    return l;
}
