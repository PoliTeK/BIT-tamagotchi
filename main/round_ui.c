// Interfaccia del designer per il display rotondo 466x466, ricostruita dalle tavole di assets/*.svg:
//   logo -> tre pop-up INFO -> personalizzazione del Bit -> "Sei sicuro?" -> menu a carosello
//   (Pratica, Accorda, Crea, Negozio, Livelli, Impostazioni) e le loro schermate.
// Nella personalizzazione il Bit è animato; le quattro file di frecce cambiano colore, occhi e bocca
// del Bit e il colore dell'interfaccia (icone e scritte). Il Bit creato compare poi in tutte le schermate
// in cui il designer ha disegnato il personaggio (accordatore, sessione), alla stessa posizione e dimensione.
// Nell'accordatore la lancetta del Bit segue il microfono: rosso stonato, giallo quasi, verde intonato.
//
// Ogni schermata è un'immagine di base; i pulsanti premuti e i fotogrammi delle animazioni sono
// "toppe" disegnate sopra. Immagini, posizioni e zone di tocco escono da tools/estrai_interfacce.py
// (assets/round/ e round_layout.h). Swipe a destra o un clic su PWR tornano indietro,
// swipe verso l'alto apre le Impostazioni (brand identity, pagina 146).

#include <stddef.h>

#include "lvgl.h"

#include "bit_assets.h"
#include "bit_audio.h"
#include "round_layout.h"
#include "round_ui.h"

// Immagine con la sua posizione sullo schermo: IMG(nome, NOME)
#define IMG(l, u) &img_##l, POS_##u

#define FRAME_MS     300
#define METRONOME_BPM 80   // pratica "a tempo": il metronomo oscilla a ogni battito
#define SLIDE_MS     260   // scorrimento tra le voci del menu
#define BIT_FRAME_MS 200  // velocità dell'animazione del Bit, come nel prototipo Figma
#define TUNER_MS     80   // ogni quanto l'accordatore legge l'ultima analisi del suono
#define HOP_PX       10

// File di frecce della personalizzazione, dall'alto in basso
enum { ROW_COLOR, ROW_EYES, ROW_MOUTH, ROW_UI_COLOR };

typedef enum {
    S_BOOT,
    S_INFO_1,
    S_INFO_2,
    S_INFO_3,
    S_COLOR,
    S_CONFIRM,
    S_MENU,
    S_PRATICA,
    S_LIBERO,
    S_TEMPO,
    S_ACCORDA,
    S_NEGOZIO,
    S_ACQUISTO,
    S_LIVELLI,
} state_t;

typedef enum { M_PRATICA, M_ACCORDA, M_CREA, M_NEGOZIO, M_LIVELLI, M_OPZIONI, MENU_COUNT } menu_t;

typedef struct {
    const lv_image_dsc_t *img;
    int x, y;
} placed_t;

typedef struct {
    round_rect_t rect;  // dove si tocca
    placed_t pressed;   // toppa da mostrare finché il dito è giù
} button_t;

static const placed_t MENU_BASE[MENU_COUNT] = {
    {IMG(menu_pratica, MENU_PRATICA)}, {IMG(menu_accorda, MENU_ACCORDA)}, {IMG(menu_crea, MENU_CREA)},
    {IMG(menu_negozio, MENU_NEGOZIO)}, {IMG(menu_livelli, MENU_LIVELLI)}, {IMG(menu_opzioni, MENU_OPZIONI)},
};

static const button_t MENU_BTN[M_OPZIONI] = {
    {RECT_MENU_PRATICA_PREMUTO, {IMG(menu_pratica_premuto, MENU_PRATICA_PREMUTO)}},
    {RECT_MENU_ACCORDA_PREMUTO, {IMG(menu_accorda_premuto, MENU_ACCORDA_PREMUTO)}},
    {RECT_MENU_CREA_PREMUTO, {IMG(menu_crea_premuto, MENU_CREA_PREMUTO)}},
    {RECT_MENU_NEGOZIO_PREMUTO, {IMG(menu_negozio_premuto, MENU_NEGOZIO_PREMUTO)}},
    {RECT_MENU_LIVELLI_PREMUTO, {IMG(menu_livelli_premuto, MENU_LIVELLI_PREMUTO)}},
};

enum { OPT_LUCE, OPT_SUONO, OPT_RESET, OPT_ARRESTO, OPT_COUNT };
static const button_t OPT_BTN[OPT_COUNT] = {
    {RECT_OPZIONI_LUCE, {IMG(opzioni_luce, OPZIONI_LUCE)}},
    {RECT_OPZIONI_SUONO, {IMG(opzioni_suono, OPZIONI_SUONO)}},
    {RECT_OPZIONI_RESET, {IMG(opzioni_reset, OPZIONI_RESET)}},
    {RECT_OPZIONI_ARRESTO, {IMG(opzioni_arresto, OPZIONI_ARRESTO)}},
};

static const placed_t INFO_BASE[3] = {{IMG(info_1, INFO_1)}, {IMG(info_2, INFO_2)}, {IMG(info_3, INFO_3)}};
static const button_t INFO_BTN[3] = {
    {RECT_INFO_1_PREMUTO, {IMG(info_1_premuto, INFO_1_PREMUTO)}},
    {RECT_INFO_2_PREMUTO, {IMG(info_2_premuto, INFO_2_PREMUTO)}},
    {RECT_INFO_3_PREMUTO, {IMG(info_3_premuto, INFO_3_PREMUTO)}},
};

static const button_t COLOR_OK = {RECT_COLORE_OK, {IMG(colore_ok, COLORE_OK)}};
static const button_t CONFIRM_NO = {RECT_CONFERMA_NO, {IMG(conferma_no, CONFERMA_NO)}};
static const button_t CONFIRM_SI = {RECT_CONFERMA_SI, {IMG(conferma_si, CONFERMA_SI)}};
static const button_t BUY_NO = {RECT_ACQUISTO_NO, {IMG(acquisto_no, ACQUISTO_NO)}};
static const button_t BUY_SI = {RECT_ACQUISTO_SI, {IMG(acquisto_si, ACQUISTO_SI)}};
static const button_t PRATICA_LIBERO = {RECT_PRATICA_LIBERO, {IMG(pratica_libero, PRATICA_LIBERO)}};
static const button_t PRATICA_TEMPO = {RECT_PRATICA_TEMPO, {IMG(pratica_tempo, PRATICA_TEMPO)}};

// Bit: fotogrammi dell'animazione (maschere colorate da image_recolor), occhi e bocche
typedef struct {
    const lv_image_dsc_t *frames[BIT_FRAME_COUNT];
    const lv_image_dsc_t *eyes[EYES_COUNT];
    const lv_image_dsc_t *mouths[MOUTH_COUNT];
    round_rect_t face[BIT_FRAME_COUNT];  // centro degli occhi (x, y) e della bocca (w, h) per fotogramma
} bit_size_t;
static const bit_size_t BIT_SIZES[BIT_SIZE_COUNT] = BIT_SIZES_INIT;

// Dove sta il Bit in ogni schermata: posizione e dimensione (indice in BIT_SIZES)
typedef struct {
    int x, y, size;
} bit_spot_t;
static const bit_spot_t SPOT_COLORE = BIT_SPOT_COLORE;
static const bit_spot_t SPOT_ACCORDA = BIT_SPOT_ACCORDA;
static const bit_spot_t SPOT_SESSIONE[] = {BIT_SPOT_SESSIONE_0, BIT_SPOT_SESSIONE_1, BIT_SPOT_SESSIONE_2};
static const uint32_t BIT_COLORS[] = BIT_COLOR_LIST;
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Pratica libera: solo il Bit e l'onda (sessione_0). A tempo: il metronomo oscilla tra le due tavole
static const placed_t METRONOME_FRAMES[] = {{IMG(sessione_1, SESSIONE_1)}, {IMG(sessione_2, SESSIONE_2)}};

// Accordatore: base con la lancetta sul rosso, toppe per gli altri stati
static const placed_t TUNER_REST = {IMG(accorda_riposo, ACCORDA_RIPOSO)};
static const placed_t TUNER_FRAME[3] = {
    [TUNE_RED] = {NULL},
    [TUNE_YELLOW] = {IMG(accorda_giallo, ACCORDA_GIALLO)},
    [TUNE_GREEN] = {IMG(accorda_verde, ACCORDA_VERDE)},
};
static const placed_t LIVELLI_FRAMES[] = {
    {NULL},
    {IMG(livelli_1, LIVELLI_1)},
    {IMG(livelli_2, LIVELLI_2)},
    {IMG(livelli_3, LIVELLI_3)},
    {IMG(livelli_4, LIVELLI_4)},
    {IMG(livelli_5, LIVELLI_5)},
    {IMG(livelli_6, LIVELLI_6)},
    {IMG(livelli_7, LIVELLI_7)},
};

static lv_obj_t *s_scr;
static lv_obj_t *s_base;
static lv_obj_t *s_base_next;  // voce del menu che entra durante lo scorrimento
static lv_obj_t *s_patch;
static lv_obj_t *s_bit;
static lv_obj_t *s_eyes;   // figli di s_bit: si muovono con lui
static lv_obj_t *s_mouth;
static lv_obj_t *s_blink;  // copre per un attimo la freccia toccata
static lv_timer_t *s_anim_timer;
static lv_timer_t *s_tuner_timer;
static lv_timer_t *s_bit_timer;
static lv_timer_t *s_boot_timer;
static const placed_t *s_frames;
static int s_frame_count;
static int s_frame;

static state_t s_state;
static int s_menu;
static int s_color;
static int s_eyes_idx = DEFAULT_EYES;
static int s_mouth_idx = DEFAULT_MOUTH;
static int s_bit_frame;
static const bit_spot_t *s_spot = &SPOT_COLORE;
static int s_ui_color;  // indice in BIT_COLORS; 0 = l'arancione originale delle grafiche
static int s_brightness_step;
static const button_t *s_pressed;  // pulsante sotto il dito
static bool s_gesture;             // il tocco è diventato uno swipe

static void set_img(lv_obj_t *obj, const placed_t *p)
{
    if (!p || !p->img) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_image_set_src(obj, p->img);
    lv_obj_set_pos(obj, p->x, p->y);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static bool inside(const round_rect_t *r, lv_point_t p)
{
    return p.x >= r->x && p.x < r->x + r->w && p.y >= r->y && p.y < r->y + r->h;
}


static void anim_timer_cb(lv_timer_t *t)
{
    s_frame = (s_frame + 1) % s_frame_count;
    set_img(s_patch, &s_frames[s_frame]);
}

// Animazione a toppe sopra l'immagine di base; period_ms è la durata di ogni fotogramma
static void start_frames(const placed_t *frames, int count, uint32_t period_ms)
{
    s_frames = frames;
    s_frame_count = count;
    s_frame = 0;
    set_img(s_patch, &frames[0]);
    lv_timer_set_period(s_anim_timer, period_ms);
    lv_timer_reset(s_anim_timer);
    lv_timer_resume(s_anim_timer);
}

static void show(state_t state);

static void place_center(lv_obj_t *obj, const lv_image_dsc_t *img, int cx, int cy)
{
    lv_image_set_src(obj, img);
    lv_obj_set_pos(obj, cx - img->header.w / 2, cy - img->header.h / 2);
}

// Fotogramma, colore, occhi e bocca del Bit alla dimensione della schermata; il viso segue il fotogramma
static void bit_refresh(void)
{
    const bit_size_t *size = &BIT_SIZES[s_spot->size];
    const round_rect_t *face = &size->face[s_bit_frame];
    lv_image_set_src(s_bit, size->frames[s_bit_frame]);
    lv_obj_set_style_image_recolor(s_bit, lv_color_hex(BIT_COLORS[s_color]), 0);
    place_center(s_eyes, size->eyes[s_eyes_idx], face->x, face->y);
    place_center(s_mouth, size->mouths[s_mouth_idx], face->w, face->h);
}

// Mostra il Bit personalizzato, animato, nel punto della schermata dove il designer lo ha disegnato
static void bit_place(const bit_spot_t *spot)
{
    s_spot = spot;
    lv_obj_set_pos(s_bit, spot->x, spot->y);
    lv_obj_remove_flag(s_bit, LV_OBJ_FLAG_HIDDEN);
    bit_refresh();
    lv_timer_resume(s_bit_timer);
}

static void bit_timer_cb(lv_timer_t *t)
{
    s_bit_frame = (s_bit_frame + 1) % BIT_FRAME_COUNT;
    bit_refresh();
}

// Accordatore: senza suono il Bit è a riposo, altrimenti la lancetta indica l'intonazione
static void tuner_timer_cb(lv_timer_t *t)
{
    const bit_audio_state_t a = bit_audio_get();
    set_img(s_patch, a.sounding && a.freq_hz > 0 ? &TUNER_FRAME[a.note.tune] : &TUNER_REST);
}

static void logo_opa_cb(void *obj, int32_t v)
{
    lv_obj_set_style_opa(obj, (lv_opa_t)v, 0);
}

static void boot_next_cb(lv_timer_t *t)
{
    s_boot_timer = NULL;
    lv_obj_set_style_opa(s_base, LV_OPA_COVER, 0);
    show(S_INFO_1);
}

static void logo_shown(lv_anim_t *a)
{
    lv_anim_t out;
    lv_anim_init(&out);
    lv_anim_set_var(&out, s_base);
    lv_anim_set_exec_cb(&out, logo_opa_cb);
    lv_anim_set_values(&out, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_duration(&out, 600);
    lv_anim_set_delay(&out, 1200);
    lv_anim_start(&out);
    s_boot_timer = lv_timer_create(boot_next_cb, 1200 + 600 + 300, NULL);
    lv_timer_set_repeat_count(s_boot_timer, 1);
}

static void show_menu(int index)
{
    s_menu = (index + MENU_COUNT) % MENU_COUNT;
    set_img(s_base, &MENU_BASE[s_menu]);
}

/* ---------- Scorrimento tra le voci del menu ---------- */

static int s_slide_dir;  // +1 la nuova voce entra da destra, -1 da sinistra
static int s_slide_to;

static void slide_cb(void *var, int32_t t)
{
    const placed_t *from = &MENU_BASE[s_menu], *to = &MENU_BASE[s_slide_to];
    lv_obj_set_x(s_base, from->x - s_slide_dir * t);
    lv_obj_set_x(s_base_next, to->x + s_slide_dir * (LV_HOR_RES - t));
}

static void slide_done(lv_anim_t *a)
{
    lv_obj_add_flag(s_base_next, LV_OBJ_FLAG_HIDDEN);
    show_menu(s_slide_to);
}

static void slide_menu(int dir)
{
    if (lv_anim_get(s_base_next, NULL)) {
        return;  // scorrimento già in corso
    }
    s_slide_dir = dir;
    s_slide_to = (s_menu + dir + MENU_COUNT) % MENU_COUNT;
    set_img(s_base_next, &MENU_BASE[s_slide_to]);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_base_next);
    lv_anim_set_exec_cb(&a, slide_cb);
    lv_anim_set_values(&a, 0, LV_HOR_RES);
    lv_anim_set_duration(&a, SLIDE_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_completed_cb(&a, slide_done);
    lv_anim_start(&a);
}

static void show(state_t state)
{
    s_state = state;
    s_pressed = NULL;
    lv_anim_delete(s_base, NULL);
    lv_anim_delete(s_bit, NULL);
    lv_anim_delete(s_base_next, NULL);
    lv_obj_add_flag(s_base_next, LV_OBJ_FLAG_HIDDEN);
    if (s_boot_timer) {
        lv_timer_delete(s_boot_timer);
        s_boot_timer = NULL;
    }
    lv_timer_pause(s_anim_timer);
    lv_timer_pause(s_tuner_timer);
    lv_timer_pause(s_bit_timer);
    bit_audio_listen(state == S_ACCORDA);
    lv_obj_set_style_opa(s_base, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_bit, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);

    switch (state) {
        case S_BOOT: {
            set_img(s_base, &(placed_t){IMG(logo, LOGO)});
            lv_obj_set_style_opa(s_base, LV_OPA_TRANSP, 0);
            lv_anim_t in;
            lv_anim_init(&in);
            lv_anim_set_var(&in, s_base);
            lv_anim_set_exec_cb(&in, logo_opa_cb);
            lv_anim_set_values(&in, LV_OPA_TRANSP, LV_OPA_COVER);
            lv_anim_set_duration(&in, 600);
            lv_anim_set_delay(&in, 300);
            lv_anim_set_completed_cb(&in, logo_shown);
            lv_anim_start(&in);
            break;
        }
        case S_INFO_1:
        case S_INFO_2:
        case S_INFO_3:
            set_img(s_base, &INFO_BASE[state - S_INFO_1]);
            break;
        case S_COLOR:
            set_img(s_base, &(placed_t){IMG(colore, COLORE)});
            bit_place(&SPOT_COLORE);
            break;
        case S_CONFIRM:
            set_img(s_base, &(placed_t){IMG(conferma, CONFERMA)});
            break;
        case S_MENU:
            show_menu(s_menu);
            break;
        case S_PRATICA:
            set_img(s_base, &(placed_t){IMG(pratica, PRATICA)});
            break;
        case S_LIBERO:
            set_img(s_base, &(placed_t){IMG(sessione_0, SESSIONE_0)});
            bit_place(&SPOT_SESSIONE[0]);
            break;
        case S_TEMPO:
            set_img(s_base, &(placed_t){IMG(sessione_0, SESSIONE_0)});
            start_frames(METRONOME_FRAMES, 2, 60000 / METRONOME_BPM);
            bit_place(&SPOT_SESSIONE[1]);
            break;
        case S_ACCORDA:
            set_img(s_base, &(placed_t){IMG(accorda_rosso, ACCORDA_ROSSO)});
            set_img(s_patch, &TUNER_REST);
            lv_timer_resume(s_tuner_timer);
            bit_place(&SPOT_ACCORDA);
            break;
        case S_NEGOZIO:
            set_img(s_base, &(placed_t){IMG(negozio, NEGOZIO)});
            break;
        case S_ACQUISTO:
            set_img(s_base, &(placed_t){IMG(acquisto, ACQUISTO)});
            break;
        case S_LIVELLI:
            set_img(s_base, &(placed_t){IMG(livelli_0, LIVELLI_0)});
            start_frames(LIVELLI_FRAMES, sizeof(LIVELLI_FRAMES) / sizeof(LIVELLI_FRAMES[0]), FRAME_MS);
            break;
    }
}

static void back(void)
{
    switch (s_state) {
        case S_LIBERO:
        case S_TEMPO:
            show(S_PRATICA);
            break;
        case S_ACQUISTO:
            show(S_NEGOZIO);
            break;
        case S_PRATICA:
        case S_ACCORDA:
        case S_NEGOZIO:
        case S_LIVELLI:
            show(S_MENU);
            break;
        case S_CONFIRM:
            show(S_COLOR);
            break;
        default:
            break;
    }
}

/* ---------- Scelta del colore ---------- */

static void blink_end_cb(lv_timer_t *t)
{
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
}


static int cycle(int value, int step, int count)
{
    return (value + step + count) % count;
}

static void hop_cb(void *obj, int32_t v)
{
    lv_obj_set_y(obj, s_spot->y - v);
}

static void arrow_touched(int i)
{
    const round_rect_t *r = &ARROWS[i];
    lv_obj_set_pos(s_blink, r->x, r->y);
    lv_obj_set_size(s_blink, r->w, r->h);
    lv_obj_remove_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    lv_timer_t *t = lv_timer_create(blink_end_cb, 120, NULL);
    lv_timer_set_repeat_count(t, 1);

    const int step = (i % 2) ? 1 : -1;
    switch (i / 2) {
        case ROW_COLOR:
            s_color = cycle(s_color, step, COUNT(BIT_COLORS));
            break;
        case ROW_EYES:
            s_eyes_idx = cycle(s_eyes_idx, step, EYES_COUNT);
            break;
        case ROW_MOUTH:
            s_mouth_idx = cycle(s_mouth_idx, step, MOUTH_COUNT);
            break;
        case ROW_UI_COLOR:
            s_ui_color = cycle(s_ui_color, step, COUNT(BIT_COLORS));
            bsp_display_set_accent(s_ui_color ? BIT_COLORS[s_ui_color] : 0);
            lv_obj_invalidate(s_scr);
            break;
    }
    bit_refresh();

    // Il Bit fa un saltello a ogni cambio
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_bit);
    lv_anim_set_exec_cb(&a, hop_cb);
    lv_anim_set_values(&a, 0, HOP_PX);
    lv_anim_set_duration(&a, 120);
    lv_anim_set_playback_duration(&a, 120);
    lv_anim_start(&a);
}

/* ---------- Tocchi ---------- */

// Pulsante sotto il punto p nella schermata attuale, o NULL
static const button_t *button_at(lv_point_t p)
{
    const button_t *list[OPT_COUNT];
    int n = 0;
    switch (s_state) {
        case S_INFO_1:
        case S_INFO_2:
        case S_INFO_3:
            list[n++] = &INFO_BTN[s_state - S_INFO_1];
            break;
        case S_COLOR:
            list[n++] = &COLOR_OK;
            break;
        case S_CONFIRM:
            list[n++] = &CONFIRM_NO;
            list[n++] = &CONFIRM_SI;
            break;
        case S_ACQUISTO:
            list[n++] = &BUY_NO;
            list[n++] = &BUY_SI;
            break;
        case S_PRATICA:
            list[n++] = &PRATICA_LIBERO;
            list[n++] = &PRATICA_TEMPO;
            break;
        case S_MENU:
            if (s_menu == M_OPZIONI) {
                for (int i = 0; i < OPT_COUNT; i++) {
                    list[n++] = &OPT_BTN[i];
                }
            } else {
                list[n++] = &MENU_BTN[s_menu];
            }
            break;
        default:
            break;
    }
    for (int i = 0; i < n; i++) {
        if (inside(&list[i]->rect, p)) {
            return list[i];
        }
    }
    return NULL;
}

static void option_selected(int option)
{
    switch (option) {
        case OPT_LUCE: {
            static const uint8_t levels[] = {100, 25, 50, 75};
            s_brightness_step = (s_brightness_step + 1) % 4;
            bsp_backlight_set(levels[s_brightness_step]);
            break;
        }
        case OPT_RESET:
            round_ui_restart();
            break;
        case OPT_ARRESTO:
            bsp_power_off();
            break;
        default:  // Suono: l'audio arriverà con la fase F5
            break;
    }
}

static void button_activated(const button_t *b)
{
    if (b >= INFO_BTN && b < INFO_BTN + 3) {
        show(s_state == S_INFO_3 ? S_COLOR : s_state + 1);
    } else if (b == &COLOR_OK) {
        show(S_CONFIRM);
    } else if (b == &CONFIRM_NO) {
        show(S_COLOR);
    } else if (b == &CONFIRM_SI) {
        s_menu = M_PRATICA;
        show(S_MENU);
    } else if (b == &BUY_NO || b == &BUY_SI) {
        show(S_NEGOZIO);
    } else if (b == &PRATICA_LIBERO) {
        show(S_LIBERO);
    } else if (b == &PRATICA_TEMPO) {
        show(S_TEMPO);
    } else if (b >= OPT_BTN && b < OPT_BTN + OPT_COUNT) {
        option_selected(b - OPT_BTN);
    } else if (b == &MENU_BTN[M_PRATICA]) {
        show(S_PRATICA);
    } else if (b == &MENU_BTN[M_ACCORDA]) {
        show(S_ACCORDA);
    } else if (b == &MENU_BTN[M_NEGOZIO]) {
        show(S_NEGOZIO);
    } else if (b == &MENU_BTN[M_LIVELLI]) {
        show(S_LIVELLI);
    }
    // Crea non ha ancora schermate: resta solo il riscontro del tasto premuto
}

static void tap(lv_point_t p)
{
    if (s_state == S_COLOR) {
        for (int i = 0; i < ARROW_COUNT; i++) {
            // Zona di tocco un po' più larga della freccia disegnata
            const round_rect_t r = {ARROWS[i].x - 12, ARROWS[i].y - 6, ARROWS[i].w + 24, ARROWS[i].h + 12};
            if (inside(&r, p)) {
                arrow_touched(i);
                return;
            }
        }
    } else if (s_state == S_NEGOZIO) {
        for (int i = 0; i < SHOP_ROW_COUNT; i++) {
            if (inside(&SHOP_ROWS[i], p)) {
                show(S_ACQUISTO);
                return;
            }
        }
    }
}

static void screen_cb(lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_active();
    lv_point_t p;
    switch (lv_event_get_code(e)) {
        case LV_EVENT_PRESSED:
            s_gesture = false;
            lv_indev_get_point(indev, &p);
            s_pressed = button_at(p);
            if (s_pressed) {
                set_img(s_patch, &s_pressed->pressed);
            }
            break;
        case LV_EVENT_GESTURE: {
            s_gesture = true;
            if (s_pressed) {
                lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
                s_pressed = NULL;
            }
            const lv_dir_t dir = lv_indev_get_gesture_dir(indev);
            if (s_state == S_MENU && (dir == LV_DIR_LEFT || dir == LV_DIR_RIGHT)) {
                slide_menu(dir == LV_DIR_LEFT ? 1 : -1);
            } else if (dir == LV_DIR_TOP && s_state >= S_MENU) {
                // Impostazioni da qualsiasi attività, dopo il primo avvio
                s_menu = M_OPZIONI;
                show(S_MENU);
            } else if (dir == LV_DIR_RIGHT) {
                back();
            }
            lv_indev_wait_release(indev);
            break;
        }
        case LV_EVENT_RELEASED: {
            if (s_gesture) {
                break;
            }
            lv_indev_get_point(indev, &p);
            const button_t *b = s_pressed;
            s_pressed = NULL;
            if (b) {
                lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
                if (inside(&b->rect, p)) {
                    button_activated(b);
                }
            } else {
                tap(p);
            }
            break;
        }
        default:
            break;
    }
}

void round_ui_on_button(bsp_button_t button, bsp_button_event_t event)
{
    if (event != BSP_BUTTON_CLICK) {
        return;
    }
    if (button == BSP_BUTTON_PWR) {
        back();
    } else if (button == BSP_BUTTON_BOOT) {
        // Scorciatoia: avanti nel primo avvio, voce successiva nel menu
        if (s_state >= S_INFO_1 && s_state <= S_INFO_3) {
            show(s_state == S_INFO_3 ? S_COLOR : s_state + 1);
        } else if (s_state == S_COLOR) {
            show(S_CONFIRM);
        } else if (s_state == S_MENU) {
            slide_menu(1);
        }
    }
}

void round_ui_restart(void)
{
    lv_screen_load(s_scr);
    s_menu = M_PRATICA;
    show(S_BOOT);
}

void round_ui_create(void)
{
    s_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_scr, lv_color_black(), 0);
    lv_obj_remove_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_GESTURE, NULL);

    s_base = lv_image_create(s_scr);
    s_base_next = lv_image_create(s_scr);
    s_patch = lv_image_create(s_scr);
    s_bit = lv_image_create(s_scr);
    lv_obj_set_style_image_recolor_opa(s_bit, LV_OPA_COVER, 0);
    s_eyes = lv_image_create(s_bit);
    s_mouth = lv_image_create(s_bit);
    lv_obj_remove_flag(s_eyes, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(s_mouth, LV_OBJ_FLAG_CLICKABLE);
    s_blink = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_blink);
    lv_obj_set_style_bg_color(s_blink, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_blink, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_base_next, LV_OBJ_FLAG_HIDDEN);
    for (lv_obj_t *o = s_base; o; o = (o == s_blink) ? NULL : lv_obj_get_sibling(o, 1)) {
        lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    }

    s_anim_timer = lv_timer_create(anim_timer_cb, FRAME_MS, NULL);
    lv_timer_pause(s_anim_timer);
    s_tuner_timer = lv_timer_create(tuner_timer_cb, TUNER_MS, NULL);
    lv_timer_pause(s_tuner_timer);
    s_bit_timer = lv_timer_create(bit_timer_cb, BIT_FRAME_MS, NULL);
    lv_timer_pause(s_bit_timer);
    round_ui_restart();
}
