// Demo F0: sette pagine da scorrere con lo swipe, pensate per verificare la scheda
// e per dare al designer un riferimento sul display vero.

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "lvgl.h"

#include "bsp.h"
#include "board_pins.h"
#include "demo_ui.h"

#define COL_BG      0x0B0B10
#define COL_LINE    0x1E1E28
#define COL_LINE2   0x34343F
#define COL_TEXT    0xF4F1EC
#define COL_MUTED   0x9A96A8
#define COL_ACCENT  0xFF6700

#define SAFE_MARGIN 20  // area sicura provvisoria in pixel reali, da confermare con la pagina Griglia

enum { PAGE_HOME, PAGE_GRID, PAGE_COLORS, PAGE_BIT, PAGE_TOUCH, PAGE_TEXT, PAGE_SYSTEM, PAGE_COUNT };

static const char *const PAGE_TITLES[PAGE_COUNT] = {
    "", "1 Griglia e angoli", "2 Colori", "3 Dimensioni del Bit", "4 Touch", "5 Testi", "6 Sistema",
};

// Palette di partenza proposta al designer (Sweetie 16 di GrafxKid) più l'arancione del Bit.
static const uint32_t PALETTE[] = {
    0x1A1C2C, 0x5D275D, 0xB13E53, 0xEF7D57, 0xFFCD75, 0xA7F070, 0x38B764, 0x257179,
    0x29366F, 0x3B5DC9, 0x41A6F6, 0x73EFF7, 0xF4F4F4, 0x94B0C2, 0x566C86, 0x333C57,
    0xFF6700,
};

static lv_obj_t *s_scr;
static lv_obj_t *s_tileview;
static lv_obj_t *s_dots[PAGE_COUNT];

static lv_obj_t *label_create(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, text);
    return label;
}

/* ---------- Bit animato ---------- */

// Il Bit disegnato a blocchi da 4 pixel (16x16 blocchi = 64x64 px) che saltella di un blocco:
// basta per provare le scale 1x, 2x e 3x sul display. Il Bit vero dell'interfaccia è in bit_view.c.
#define BIT_W     64
#define BIT_H     64
#define BIT_BLOCK 4
#define BIT_FRAMES 4
#define BIT_FPS   4
#define BIT_COLOR 0xFF6700

static const char *const BIT_MAP[BIT_H / BIT_BLOCK] = {
    "................",
    "................",
    "................",
    "....##..........",
    "....######......",
    "....########....",
    "....########....",
    "....####o#o#....",
    "....####o#o#....",
    "....########....",
    ".....####o##....",
    ".....#######....",
    "......#####.....",
    "................",
    "................",
    "................",
};

// RGB565A8: prima 64x64 colori a 16 bit, poi 64x64 byte di trasparenza.
static uint16_t s_bit_buf[BIT_W * BIT_H * 3 / 2];
static const lv_image_dsc_t s_bit_dsc = {
    .header = {
        .magic = LV_IMAGE_HEADER_MAGIC,
        .cf = LV_COLOR_FORMAT_RGB565A8,
        .w = BIT_W,
        .h = BIT_H,
        .stride = BIT_W * 2,
    },
    .data_size = sizeof(s_bit_buf),
    .data = (const uint8_t *)s_bit_buf,
};
static lv_obj_t *s_bit_imgs[2];
static int s_bit_frame;
static int s_bit_scale = 2;

// Fotogrammi 1 e 2: il Bit è un blocco più in alto
static void bit_load_frame(int frame)
{
    const int lift = (frame == 1 || frame == 2) ? 1 : 0;
    const uint16_t body = lv_color_to_u16(lv_color_hex(BIT_COLOR));
    uint8_t *alpha = (uint8_t *)&s_bit_buf[BIT_W * BIT_H];
    for (int y = 0; y < BIT_H; y++) {
        const int row = y / BIT_BLOCK + lift;
        for (int x = 0; x < BIT_W; x++) {
            const char c = row < BIT_H / BIT_BLOCK ? BIT_MAP[row][x / BIT_BLOCK] : '.';
            s_bit_buf[y * BIT_W + x] = c == '#' ? body : 0;
            alpha[y * BIT_W + x] = c == '.' ? 0 : 255;
        }
    }
}

static void bit_anim_cb(lv_timer_t *timer)
{
    s_bit_frame = (s_bit_frame + 1) % BIT_FRAMES;
    bit_load_frame(s_bit_frame);
    lv_image_cache_drop(&s_bit_dsc);
    for (int i = 0; i < 2; i++) {
        if (s_bit_imgs[i]) {
            lv_obj_invalidate(s_bit_imgs[i]);
        }
    }
}

static lv_obj_t *bit_image_create(lv_obj_t *parent, int slot, int scale)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, &s_bit_dsc);
    lv_image_set_antialias(img, false);  // ingrandimento a blocchi, senza sfumare i pixel
    lv_image_set_scale(img, LV_SCALE_NONE * scale);
    s_bit_imgs[slot] = img;
    return img;
}

/* ---------- Pagine ---------- */

static lv_obj_t *page_create(int index)
{
    lv_dir_t dir = LV_DIR_HOR;
    if (index == 0) {
        dir = LV_DIR_RIGHT;
    } else if (index == PAGE_COUNT - 1) {
        dir = LV_DIR_LEFT;
    }
    lv_obj_t *tile = lv_tileview_add_tile(s_tileview, index, 0, dir);
    lv_obj_remove_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *page = tile;
#if LCD_ROUND
    // Sul display rotondo le pagine stanno in un riquadro 240x280 al centro, tutto dentro il cerchio
    page = lv_obj_create(tile);
    lv_obj_remove_style_all(page);
    lv_obj_set_size(page, 240, 280);
    lv_obj_center(page);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
#endif
    if (PAGE_TITLES[index][0]) {
        lv_obj_t *title = label_create(page, &lv_font_montserrat_16, COL_TEXT, PAGE_TITLES[index]);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);
    }
    return page;
}

// La pagina occupa tutto lo schermo o solo il riquadro centrale: qui serve sempre lo schermo intero
static lv_obj_t *page_screen(lv_obj_t *page)
{
    return LCD_ROUND ? lv_obj_get_parent(page) : page;
}

static void page_home(lv_obj_t *tile)
{
    lv_obj_t *title = label_create(tile, &lv_font_montserrat_28, COL_ACCENT, "BIT");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 26);

    lv_obj_t *img = bit_image_create(tile, 0, 2);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, -6);

    lv_obj_t *sub = label_create(tile, &lv_font_montserrat_14, COL_TEXT, "demo hardware - fase F0");
    lv_obj_align(sub, LV_ALIGN_BOTTOM_MID, 0, -66);

    lv_obj_t *hint = label_create(tile, &lv_font_montserrat_14, COL_MUTED, "scorri  " LV_SYMBOL_LEFT "  " LV_SYMBOL_RIGHT);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -44);

    char ver[48];
    snprintf(ver, sizeof(ver), "firmware %s", esp_app_get_description()->version);
    lv_obj_t *v = label_create(tile, &lv_font_montserrat_12, COL_MUTED, ver);
    lv_obj_align(v, LV_ALIGN_BOTTOM_MID, 0, -26);
}

// Griglia ogni 20 px (10 pixel logici), area sicura e archi di raggio 30/40/50 px negli angoli:
// guardando il display si vede quale arco segue meglio il bordo arrotondato del pannello.
static const struct {
    int radius;
    uint32_t color;
} CORNER_ARCS[] = {{30, 0x41A6F6}, {40, 0x38B764}, {50, 0xFFCD75}};

static void grid_draw_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_current_target(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_area_t a;
    lv_obj_get_coords(obj, &a);

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.width = 1;
    for (int x = 0; x < LCD_H_RES; x += 20) {
        line.color = lv_color_hex(x % 40 ? COL_LINE : COL_LINE2);
        line.p1.x = a.x1 + x;
        line.p1.y = a.y1;
        line.p2.x = a.x1 + x;
        line.p2.y = a.y2;
        lv_draw_line(layer, &line);
    }
    for (int y = 0; y < LCD_V_RES; y += 20) {
        line.color = lv_color_hex(y % 40 ? COL_LINE : COL_LINE2);
        line.p1.x = a.x1;
        line.p1.y = a.y1 + y;
        line.p2.x = a.x2;
        line.p2.y = a.y1 + y;
        lv_draw_line(layer, &line);
    }

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_opa = LV_OPA_TRANSP;
    rect.border_color = lv_color_hex(COL_ACCENT);
    rect.border_width = 1;
    rect.border_opa = LV_OPA_COVER;
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.width = 2;
#if LCD_ROUND
    // Display rotondo: l'area sicura è un cerchio
    arc.color = lv_color_hex(COL_ACCENT);
    arc.width = 1;
    arc.radius = LCD_H_RES / 2 - SAFE_MARGIN;
    arc.center.x = (a.x1 + a.x2) / 2;
    arc.center.y = (a.y1 + a.y2) / 2;
    arc.start_angle = 0;
    arc.end_angle = 360;
    lv_draw_arc(layer, &arc);
    return;
#endif
    lv_area_t safe = {a.x1 + SAFE_MARGIN, a.y1 + SAFE_MARGIN, a.x2 - SAFE_MARGIN, a.y2 - SAFE_MARGIN};
    lv_draw_rect(layer, &rect, &safe);

    for (size_t i = 0; i < sizeof(CORNER_ARCS) / sizeof(CORNER_ARCS[0]); i++) {
        const int r = CORNER_ARCS[i].radius;
        arc.radius = r;
        arc.color = lv_color_hex(CORNER_ARCS[i].color);
        // Angoli LVGL: 0 = destra, crescono in senso orario.
        const struct {
            int cx, cy, start;
        } corners[] = {
            {a.x1 + r, a.y1 + r, 180},
            {a.x2 - r, a.y1 + r, 270},
            {a.x2 - r, a.y2 - r, 0},
            {a.x1 + r, a.y2 - r, 90},
        };
        for (int c = 0; c < 4; c++) {
            arc.center.x = corners[c].cx;
            arc.center.y = corners[c].cy;
            arc.start_angle = corners[c].start;
            arc.end_angle = corners[c].start + 90;
            lv_draw_arc(layer, &arc);
        }
    }
}

static void page_grid(lv_obj_t *tile)
{
    lv_obj_t *canvas = lv_obj_create(page_screen(tile));
    lv_obj_remove_style_all(canvas);
    lv_obj_set_size(canvas, LCD_H_RES, LCD_V_RES);
    lv_obj_remove_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(canvas, grid_draw_cb, LV_EVENT_DRAW_MAIN_END, NULL);
    lv_obj_move_background(canvas);

    lv_obj_t *legend = lv_obj_create(tile);
    lv_obj_remove_style_all(legend);
    lv_obj_set_size(legend, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(legend, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(legend, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(legend, 4, 0);
    lv_obj_set_style_bg_color(legend, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_bg_opa(legend, LV_OPA_80, 0);
    lv_obj_set_style_pad_all(legend, 6, 0);
    lv_obj_center(legend);
    lv_obj_remove_flag(legend, LV_OBJ_FLAG_CLICKABLE);
    label_create(legend, &lv_font_montserrat_12, COL_TEXT, "quadretti: 20 px = 10 px logici");
    label_create(legend, &lv_font_montserrat_12, COL_ACCENT, "area sicura: margine 20 px");
    if (LCD_ROUND) {
        return;
    }
    for (size_t i = 0; i < sizeof(CORNER_ARCS) / sizeof(CORNER_ARCS[0]); i++) {
        char text[40];
        snprintf(text, sizeof(text), "angolo raggio %d px", CORNER_ARCS[i].radius);
        label_create(legend, &lv_font_montserrat_12, CORNER_ARCS[i].color, text);
    }
    label_create(legend, &lv_font_montserrat_12, COL_MUTED, "quale arco segue il bordo?");
}

static void page_colors(lv_obj_t *tile)
{
    lv_obj_t *grid = lv_obj_create(tile);
    lv_obj_remove_style_all(grid);
    lv_obj_set_size(grid, 4 * 44 + 3 * 4, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(grid, 4, 0);
    lv_obj_set_style_pad_column(grid, 4, 0);
    lv_obj_align(grid, LV_ALIGN_TOP_MID, 0, 44);
    lv_obj_remove_flag(grid, LV_OBJ_FLAG_CLICKABLE);
    for (size_t i = 0; i < sizeof(PALETTE) / sizeof(PALETTE[0]); i++) {
        lv_obj_t *sw = lv_obj_create(grid);
        lv_obj_remove_style_all(sw);
        lv_obj_set_size(sw, 44, 24);
        lv_obj_set_style_bg_color(sw, lv_color_hex(PALETTE[i]), 0);
        lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
        lv_obj_remove_flag(sw, LV_OBJ_FLAG_CLICKABLE);
    }

    // Sfumature: in RGB565 si vedono i gradini (banding).
    const uint32_t grads[][2] = {{0x000000, 0xFFFFFF}, {0x1A1C2C, COL_ACCENT}};
    for (int i = 0; i < 2; i++) {
        lv_obj_t *bar = lv_obj_create(tile);
        lv_obj_remove_style_all(bar);
        lv_obj_set_size(bar, 188, 14);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(bar, lv_color_hex(grads[i][0]), 0);
        lv_obj_set_style_bg_grad_color(bar, lv_color_hex(grads[i][1]), 0);
        lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_HOR, 0);
        lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 192 + i * 20);
        lv_obj_remove_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    }
    lv_obj_t *note = label_create(tile, &lv_font_montserrat_12, COL_MUTED, "16 bit: sfumature a gradini");
    lv_obj_align(note, LV_ALIGN_TOP_MID, 0, 236);
}

static lv_obj_t *s_bit_scale_label;

static void bit_scale_update(void)
{
    lv_image_set_scale(s_bit_imgs[1], LV_SCALE_NONE * s_bit_scale);
    lv_label_set_text_fmt(s_bit_scale_label, "64 x 64  x%d  =  %d x %d px", s_bit_scale, 64 * s_bit_scale,
                          64 * s_bit_scale);
}

static void bit_page_click_cb(lv_event_t *e)
{
    s_bit_scale = s_bit_scale % 3 + 1;
    bit_scale_update();
}

static void page_bit(lv_obj_t *tile)
{
    lv_obj_t *img = bit_image_create(tile, 1, s_bit_scale);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
    s_bit_scale_label = label_create(tile, &lv_font_montserrat_14, COL_TEXT, "");
    lv_obj_align(s_bit_scale_label, LV_ALIGN_BOTTOM_MID, 0, -48);
    lv_obj_t *hint = label_create(tile, &lv_font_montserrat_12, COL_MUTED, "tocca per cambiare scala");
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_obj_add_event_cb(tile, bit_page_click_cb, LV_EVENT_CLICKED, NULL);
    bit_scale_update();
}

static lv_obj_t *s_touch_marker;
static lv_obj_t *s_touch_label;

static void touch_cb(lv_event_t *e)
{
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    lv_obj_remove_flag(s_touch_marker, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(s_touch_marker, p.x - 10, p.y - 10);
    lv_label_set_text_fmt(s_touch_label, "x %d   y %d\nlogico %d, %d", (int)p.x, (int)p.y, (int)p.x / 2,
                          (int)p.y / 2);
}

static void page_touch(lv_obj_t *tile)
{
    s_touch_label = label_create(tile, &lv_font_montserrat_20, COL_TEXT, "tocca lo schermo");
    lv_obj_center(s_touch_label);
    lv_obj_t *hint = label_create(tile, &lv_font_montserrat_12, COL_MUTED, "prova anche vicino ai bordi");
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -30);

    s_touch_marker = lv_obj_create(page_screen(tile));
    lv_obj_remove_style_all(s_touch_marker);
    lv_obj_set_size(s_touch_marker, 20, 20);
    lv_obj_set_style_radius(s_touch_marker, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_color(s_touch_marker, lv_color_hex(COL_ACCENT), 0);
    lv_obj_set_style_border_width(s_touch_marker, 2, 0);
    lv_obj_add_flag(s_touch_marker, LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_FLOATING);
    lv_obj_remove_flag(s_touch_marker, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_add_event_cb(page_screen(tile), touch_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(page_screen(tile), touch_cb, LV_EVENT_PRESSING, NULL);
}

static void page_text(lv_obj_t *tile)
{
    static const struct {
        const lv_font_t *font;
        const char *text;
    } samples[] = {
        {&lv_font_montserrat_12, "12 px - Ciao, sono il tuo Bit!"},
        {&lv_font_montserrat_14, "14 px - Ciao, sono Bit!"},
        {&lv_font_montserrat_16, "16 px - Ciao, sono Bit!"},
        {&lv_font_montserrat_20, "20 px - Training"},
        {&lv_font_montserrat_28, "28 px - A2"},
    };
    int y = 48;
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        lv_obj_t *l = label_create(tile, samples[i].font, COL_TEXT, samples[i].text);
        lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
        y += lv_font_get_line_height(samples[i].font) + 10;
    }
    lv_obj_t *note = label_create(tile, &lv_font_montserrat_12, COL_MUTED,
                                  "font LVGL di sistema (senza accenti)");
    lv_obj_align(note, LV_ALIGN_BOTTOM_MID, 0, -28);
}

static lv_obj_t *s_sys_label;

static void system_update_cb(lv_timer_t *timer)
{
    const int mv = bsp_battery_mv();
    char bat[32];
    if (mv < 0) {
        snprintf(bat, sizeof(bat), "n/d");
    } else {
        int pct = (mv - 3300) * 100 / (4200 - 3300);
        pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
        snprintf(bat, sizeof(bat), "%d.%02d V  ~%d%%", mv / 1000, (mv % 1000) / 10, pct);
    }
    const int up = (int)(esp_timer_get_time() / 1000000);
    lv_label_set_text_fmt(s_sys_label,
                          "batteria  %s\n"
                          "RAM libera  %u KB (min %u KB)\n"
                          "acceso da  %02d:%02d:%02d\n"
                          "ESP-IDF  %s",
                          bat, (unsigned)(heap_caps_get_free_size(MALLOC_CAP_DEFAULT) / 1024),
                          (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT) / 1024), up / 3600,
                          up / 60 % 60, up % 60, esp_get_idf_version());
}

static void brightness_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_current_target(e);
    bsp_backlight_set((uint8_t)lv_slider_get_value(slider));
}

static void page_system(lv_obj_t *tile)
{
    s_sys_label = label_create(tile, &lv_font_montserrat_12, COL_TEXT, "");
    lv_obj_set_style_text_line_space(s_sys_label, 4, 0);
    lv_obj_align(s_sys_label, LV_ALIGN_TOP_MID, 0, 44);

    lv_obj_t *bl = label_create(tile, &lv_font_montserrat_12, COL_MUTED, "luminosita");
    lv_obj_align(bl, LV_ALIGN_TOP_MID, 0, 128);
    lv_obj_t *slider = lv_slider_create(tile);
    lv_obj_set_width(slider, 160);
    lv_slider_set_range(slider, 5, 100);
    lv_slider_set_value(slider, 80, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider, lv_color_hex(COL_ACCENT), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_hex(COL_ACCENT), LV_PART_KNOB);
    lv_obj_align(slider, LV_ALIGN_TOP_MID, 0, 150);
    lv_obj_add_event_cb(slider, brightness_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *keys = label_create(tile, &lv_font_montserrat_12, COL_MUTED,
                                  "PWR: clic = Sistema, 2 clic = Home\n"
                                  "PWR tenuto 5 s = spegni (a batteria)\n"
                                  "BOOT: clic = pagina successiva");
    lv_obj_set_style_text_line_space(keys, 3, 0);
    lv_obj_align(keys, LV_ALIGN_BOTTOM_MID, 0, -30);

    system_update_cb(NULL);
    lv_timer_create(system_update_cb, 1000, NULL);
}

/* ---------- Indicatore di pagina ---------- */

static void dots_update(int page)
{
    for (int i = 0; i < PAGE_COUNT; i++) {
        lv_obj_set_style_bg_color(s_dots[i], lv_color_hex(i == page ? COL_ACCENT : COL_LINE2), 0);
    }
}

static int active_page(void)
{
    return (int)lv_obj_get_index(lv_tileview_get_tile_active(s_tileview));
}

static void tile_changed_cb(lv_event_t *e)
{
    dots_update(active_page());
}

static void dots_create(void)
{
    lv_obj_t *row = lv_obj_create(s_scr);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 6, 0);
    lv_obj_align(row, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);
    for (int i = 0; i < PAGE_COUNT; i++) {
        s_dots[i] = lv_obj_create(row);
        lv_obj_remove_style_all(s_dots[i]);
        lv_obj_set_size(s_dots[i], 6, 6);
        lv_obj_set_style_bg_opa(s_dots[i], LV_OPA_COVER, 0);
    }
    dots_update(0);
}

/* ---------- Tasti ---------- */

static void overlay_close_cb(lv_timer_t *timer)
{
    lv_obj_delete(lv_timer_get_user_data(timer));
}

void demo_ui_on_button(bsp_button_t button, bsp_button_event_t event, void *ctx)
{
    if (button == BSP_BUTTON_PWR && event == BSP_BUTTON_LONG_PRESS) {
        if (bsp_lock(100)) {
            lv_obj_t *overlay = label_create(lv_layer_top(), &lv_font_montserrat_16, COL_TEXT,
                                             "Spegnimento...\n\nvia USB la scheda\nresta accesa");
            lv_obj_set_size(overlay, LCD_H_RES, LCD_V_RES);
            lv_obj_set_style_bg_color(overlay, lv_color_hex(COL_BG), 0);
            lv_obj_set_style_bg_opa(overlay, LV_OPA_COVER, 0);
            lv_obj_set_style_pad_top(overlay, 100, 0);
            lv_timer_t *t = lv_timer_create(overlay_close_cb, 3000, overlay);
            lv_timer_set_repeat_count(t, 1);
            lv_refr_now(NULL);
            bsp_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(600));
        bsp_power_off();
        return;
    }

    if (!bsp_lock(100)) {
        return;
    }
    int page = active_page();
    if (button == BSP_BUTTON_PWR && event == BSP_BUTTON_CLICK) {
        page = page == PAGE_SYSTEM ? PAGE_HOME : PAGE_SYSTEM;
    } else if (button == BSP_BUTTON_PWR && event == BSP_BUTTON_DOUBLE_CLICK) {
        page = PAGE_HOME;
    } else if (button == BSP_BUTTON_BOOT && event == BSP_BUTTON_CLICK) {
        page = (page + 1) % PAGE_COUNT;
    }
    lv_tileview_set_tile_by_index(s_tileview, page, 0, LV_ANIM_ON);
    dots_update(page);
    bsp_unlock();
}

void demo_ui_show(void)
{
    lv_screen_load(s_scr);
}

void demo_ui_create(void)
{
    s_scr = lv_obj_create(NULL);
    lv_obj_t *scr = s_scr;
    lv_obj_set_style_bg_color(scr, lv_color_hex(COL_BG), 0);

    s_tileview = lv_tileview_create(scr);
    lv_obj_set_style_bg_color(s_tileview, lv_color_hex(COL_BG), 0);
    lv_obj_set_scrollbar_mode(s_tileview, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(s_tileview, tile_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);

    bit_load_frame(0);
    void (*const builders[PAGE_COUNT])(lv_obj_t *) = {
        page_home, page_grid, page_colors, page_bit, page_touch, page_text, page_system,
    };
    for (int i = 0; i < PAGE_COUNT; i++) {
        builders[i](page_create(i));
    }
    lv_timer_create(bit_anim_cb, 1000 / BIT_FPS, NULL);
    dots_create();
}
