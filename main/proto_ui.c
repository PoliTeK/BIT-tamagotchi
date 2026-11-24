// Prototipo del designer, ricostruito dalle schermate del file Figma "Bit":
// avvio con il logo, tre pop-up INFO con il pulsante AVANTI, scelta del colore del Bit
// (seconda fila di frecce; le altre file per ora danno solo un riscontro).
// Le immagini arrivano da assets/figma/ (assets/figma_466/ per il display rotondo) e sono convertite
// in fase di build (tools/png_to_lvgl.py).
//
// Tutte le misure sono nelle coordinate del design 240x280; UI() e le origini UI_OX/UI_OY le portano
// sullo schermo della scheda. Sul display rotondo 466x466 il design è ingrandito 1,4 volte e centrato.

#include "lvgl.h"

#include "board_pins.h"
#include "bit_assets.h"
#include "proto_ui.h"

#if CONFIG_BIT_BOARD_AMOLED_132
#define UI_NUM   7
#define UI_DEN   5
#define IMG_LOGO img_logo_politek_126
#define EVEN(v)  ((v) & ~1)  // le immagini ingrandite partono da coordinate pari
#else
#define UI_NUM   1
#define UI_DEN   1
#define IMG_LOGO img_logo_politek_90
#define EVEN(v)  (v)
#endif
#define UI(v) ((v) * UI_NUM / UI_DEN)
#define UI_OX ((LCD_H_RES - UI(240)) / 2)
#define UI_OY ((LCD_V_RES - UI(280)) / 2)

// Posizioni di logo e Bit, le stesse usate da tools/genera_asset_466.py
#define LOGO_X       (UI_OX + EVEN(UI(75)))
#define LOGO_Y       (UI_OY + EVEN(UI(95)))
#define BIT_X        (UI_OX + EVEN(UI(58)))
#define BIT_Y        (UI_OY + EVEN(UI(70)))
#define BIT_FRAME_MS 200

// Frecce della schermata del colore: quattro file, a sinistra e a destra del Bit.
// Solo la seconda fila cambia il colore; le altre per ora danno solo un riscontro.
#define ARROW_ROWS      4
#define ARROW_COLOR_ROW 1
#define ARROW_ROW_Y0    50  // prima riga della prima fila
#define ARROW_ROW_STEP  51  // distanza tra le file
#define ARROW_H         25
#define ARROW_W         18
#define ARROW_LEFT_X    20
#define ARROW_RIGHT_X   202

// Zona del pulsante AVANTI nelle schermate INFO
#define BTN_X 19
#define BTN_Y 209
#define BTN_W 202
#define BTN_H 53

typedef enum { STEP_BOOT, STEP_INFO_1, STEP_INFO_2, STEP_INFO_3, STEP_COLOR } step_t;

typedef struct {
    const lv_image_dsc_t *img;
    int x, y;
} placed_t;

static const placed_t INFO[3][2] = {
    {{&img_info_1, IMG_INFO_1_X, IMG_INFO_1_Y}, {&img_info_1_premuto, IMG_INFO_1_PREMUTO_X, IMG_INFO_1_PREMUTO_Y}},
    {{&img_info_2, IMG_INFO_2_X, IMG_INFO_2_Y}, {&img_info_2_premuto, IMG_INFO_2_PREMUTO_X, IMG_INFO_2_PREMUTO_Y}},
    {{&img_info_3, IMG_INFO_3_X, IMG_INFO_3_Y}, {&img_info_3_premuto, IMG_INFO_3_PREMUTO_X, IMG_INFO_3_PREMUTO_Y}},
};

static const lv_image_dsc_t *const BIT_FRAMES[2][4] = {
    {&img_bit_arancione_0, &img_bit_arancione_1, &img_bit_arancione_2, &img_bit_arancione_3},
    {&img_bit_azzurro_0, &img_bit_azzurro_1, &img_bit_azzurro_2, &img_bit_azzurro_3},
};

static lv_obj_t *s_scr;
static lv_obj_t *s_bg;
static lv_obj_t *s_logo;
static lv_obj_t *s_bit;
static lv_obj_t *s_btn;
static lv_obj_t *s_blink;  // rettangolo nero che copre per un attimo la freccia toccata
static lv_timer_t *s_bit_timer;
static lv_timer_t *s_step_timer;
static step_t s_step;
static int s_color;
static int s_frame;

static void place(lv_obj_t *img, const placed_t *p)
{
    lv_image_set_src(img, p->img);
    lv_obj_set_pos(img, UI_OX + p->x, UI_OY + p->y);
}

static void show_step(step_t step);

static void bit_timer_cb(lv_timer_t *t)
{
    s_frame = (s_frame + 1) % 4;
    lv_image_set_src(s_bit, BIT_FRAMES[s_color][s_frame]);
}

static void step_timer_cb(lv_timer_t *t)
{
    s_step_timer = NULL;
    show_step(STEP_INFO_1);
}

static void logo_opa_cb(void *obj, int32_t v)
{
    lv_obj_set_style_opa(obj, (lv_opa_t)v, 0);
}

static void logo_faded_out(lv_anim_t *a)
{
    // Breve pausa sul nero, come nella terza schermata del Figma
    s_step_timer = lv_timer_create(step_timer_cb, 300, NULL);
    lv_timer_set_repeat_count(s_step_timer, 1);
}

static void logo_faded_in(lv_anim_t *a)
{
    lv_anim_t out;
    lv_anim_init(&out);
    lv_anim_set_var(&out, s_logo);
    lv_anim_set_exec_cb(&out, logo_opa_cb);
    lv_anim_set_values(&out, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_duration(&out, 600);
    lv_anim_set_delay(&out, 1200);
    lv_anim_set_completed_cb(&out, logo_faded_out);
    lv_anim_start(&out);
}

static void show_step(step_t step)
{
    s_step = step;
    lv_anim_delete(s_logo, NULL);
    if (s_step_timer) {
        lv_timer_delete(s_step_timer);
        s_step_timer = NULL;
    }
    lv_obj_add_flag(s_logo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_bg, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_bit, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_btn, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(s_bit_timer);

    switch (step) {
        case STEP_BOOT: {
            lv_obj_remove_flag(s_logo, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_opa(s_logo, LV_OPA_TRANSP, 0);
            lv_anim_t in;
            lv_anim_init(&in);
            lv_anim_set_var(&in, s_logo);
            lv_anim_set_exec_cb(&in, logo_opa_cb);
            lv_anim_set_values(&in, LV_OPA_TRANSP, LV_OPA_COVER);
            lv_anim_set_duration(&in, 600);
            lv_anim_set_delay(&in, 400);
            lv_anim_set_completed_cb(&in, logo_faded_in);
            lv_anim_start(&in);
            break;
        }
        case STEP_INFO_1:
        case STEP_INFO_2:
        case STEP_INFO_3:
            place(s_bg, &INFO[step - STEP_INFO_1][0]);
            lv_obj_remove_flag(s_bg, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(s_btn, LV_OBJ_FLAG_HIDDEN);
            break;
        case STEP_COLOR:
            lv_image_set_src(s_bg, &img_colore_sfondo);
            lv_obj_set_pos(s_bg, UI_OX + IMG_COLORE_SFONDO_X, UI_OY + IMG_COLORE_SFONDO_Y);
            lv_obj_remove_flag(s_bg, LV_OBJ_FLAG_HIDDEN);
            s_frame = 0;
            lv_image_set_src(s_bit, BIT_FRAMES[s_color][0]);
            lv_obj_remove_flag(s_bit, LV_OBJ_FLAG_HIDDEN);
            lv_timer_resume(s_bit_timer);
            break;
    }
}

static void next_step(void)
{
    if (s_step < STEP_COLOR) {
        show_step(s_step + 1);
    }
}

static void change_color(int dir)
{
    s_color = (s_color + dir + 2) % 2;
    lv_image_set_src(s_bit, BIT_FRAMES[s_color][s_frame]);
}

// Pulsante AVANTI: premuto mostra la versione "premuta" del Figma, al rilascio si va avanti.
static void btn_cb(lv_event_t *e)
{
    const int info = s_step - STEP_INFO_1;
    if (info < 0 || info > 2) {
        return;
    }
    switch (lv_event_get_code(e)) {
        case LV_EVENT_PRESSED:
            place(s_bg, &INFO[info][1]);
            break;
        case LV_EVENT_PRESS_LOST:
            place(s_bg, &INFO[info][0]);
            break;
        case LV_EVENT_CLICKED:
            next_step();
            break;
        default:
            break;
    }
}

static void blink_end_cb(lv_timer_t *t)
{
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
}

static void hop_cb(void *obj, int32_t v)
{
    lv_obj_set_y(obj, BIT_Y - v);
}

// Riscontro di un tocco su una freccia: la freccia sparisce per un attimo e il Bit fa un saltello.
static void arrow_feedback(int row, bool right, bool hop)
{
    lv_obj_set_pos(s_blink, UI_OX + UI(right ? ARROW_RIGHT_X : ARROW_LEFT_X),
                   UI_OY + UI(ARROW_ROW_Y0 + row * ARROW_ROW_STEP));
    lv_obj_remove_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    lv_timer_t *t = lv_timer_create(blink_end_cb, 120, NULL);
    lv_timer_set_repeat_count(t, 1);

    if (hop) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, s_bit);
        lv_anim_set_exec_cb(&a, hop_cb);
        lv_anim_set_values(&a, 0, UI(8));
        lv_anim_set_duration(&a, 120);
        lv_anim_set_playback_duration(&a, 120);
        lv_anim_start(&a);
    }
}

static void screen_cb(lv_event_t *e)
{
    if (s_step != STEP_COLOR) {
        return;
    }
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    // Dalle coordinate dello schermo a quelle del design
    p.x = (p.x - UI_OX) * UI_DEN / UI_NUM;
    p.y = (p.y - UI_OY) * UI_DEN / UI_NUM;
    // Zone di tocco più larghe del disegno: le frecce sono piccole
    bool right;
    if (p.x <= ARROW_LEFT_X + ARROW_W + 14) {
        right = false;
    } else if (p.x >= ARROW_RIGHT_X - 14) {
        right = true;
    } else {
        return;
    }
    const int row = (p.y - ARROW_ROW_Y0 + (ARROW_ROW_STEP - ARROW_H) / 2) / ARROW_ROW_STEP;
    if (p.y < ARROW_ROW_Y0 - 13 || row < 0 || row >= ARROW_ROWS) {
        return;
    }
    if (row == ARROW_COLOR_ROW) {
        arrow_feedback(row, right, false);
        change_color(right ? 1 : -1);
    } else {
        arrow_feedback(row, right, true);
    }
}

void proto_ui_on_button(bsp_button_t button, bsp_button_event_t event)
{
    if (button == BSP_BUTTON_PWR && event == BSP_BUTTON_CLICK) {
        proto_ui_restart();
    } else if (button == BSP_BUTTON_BOOT && event == BSP_BUTTON_CLICK) {
        if (s_step == STEP_COLOR) {
            change_color(1);
        } else {
            next_step();
        }
    }
}

void proto_ui_restart(void)
{
    lv_screen_load(s_scr);
    show_step(STEP_BOOT);
}

void proto_ui_create(void)
{
    s_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_scr, lv_color_black(), 0);
    lv_obj_remove_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_SHORT_CLICKED, NULL);

    s_bg = lv_image_create(s_scr);
    s_logo = lv_image_create(s_scr);
    lv_image_set_src(s_logo, &IMG_LOGO);
    lv_obj_set_pos(s_logo, LOGO_X, LOGO_Y);
    s_bit = lv_image_create(s_scr);
    lv_obj_set_pos(s_bit, BIT_X, BIT_Y);
    lv_obj_remove_flag(s_bit, LV_OBJ_FLAG_CLICKABLE);

    s_blink = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_blink);
    lv_obj_set_size(s_blink, UI(ARROW_W), UI(ARROW_H));
    lv_obj_set_style_bg_color(s_blink, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_blink, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_blink, LV_OBJ_FLAG_CLICKABLE);

    s_btn = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_btn);
    lv_obj_set_pos(s_btn, UI_OX + UI(BTN_X), UI_OY + UI(BTN_Y));
    lv_obj_set_size(s_btn, UI(BTN_W), UI(BTN_H));
    lv_obj_add_event_cb(s_btn, btn_cb, LV_EVENT_ALL, NULL);

    s_bit_timer = lv_timer_create(bit_timer_cb, BIT_FRAME_MS, NULL);
    proto_ui_restart();
}
