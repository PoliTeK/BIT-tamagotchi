// Interfaccia del designer per il display rotondo 466x466, ricostruita dalle tavole di assets/interfacce.svg:
//   logo -> tre pop-up INFO -> personalizzazione del Bit -> "Sei sicuro?" -> menu a carosello
//   (il Bit, Pratica, Accorda, Negozio, Livelli, Impostazioni, Cosmetici) e le loro schermate.
// La creazione ha quattro file di frecce (colore interfaccia, occhi, bocca, colore del Bit);
// Cosmetici / guardaroba le stesse quattro più la quinta per il cosmetico.
// Dopo il primo avvio (stato salvato in NVS da bit_game) si parte direttamente dal Bit nel carosello.
//
// Ogni schermata è un'immagine di base; i pulsanti premuti e i fotogrammi delle animazioni sono
// "toppe" disegnate sopra. Immagini, posizioni e zone di tocco escono da tools/estrai_interfacce.py
// (assets/round/ e round_layout.h). Swipe a destra o un clic su PWR tornano indietro,
// swipe verso l'alto apre le Impostazioni (brand identity, pagina 146).

#include <stddef.h>

#include "esp_log.h"
#include "lvgl.h"
#include "sdkconfig.h"

#include "bsp.h"
#include "bit_assets.h"
#include "bit_audio.h"
#include "bit_game.h"
#include "round_layout.h"
#include "round_ui.h"

// Immagine con la sua posizione sullo schermo: IMG(nome, NOME)
#define IMG(l, u) &img_##l, POS_##u

#define METRONOME_BPM 80   // pratica "a tempo": il metronomo oscilla a ogni battito
#define SLIDE_MS     260   // scorrimento tra le voci del menu
#define BIT_FRAME_MS 200   // velocità dell'animazione del Bit, come nel prototipo Figma
#define AUDIO_MS     80    // ogni quanto accordatore e sessione leggono l'ultima analisi del suono
#define HOP_PX       10
#define RESET_CONFIRM_MS 3000  // Reset: va toccato due volte entro questo tempo
#define HUD_MIN_DIGITS 3       // il contatore mostra almeno tre cifre, come "001" nelle tavole
#define HUD_MAX_DIGITS 6

static const char *TAG = "round_ui";

// File di frecce, dall'alto in basso. La creazione del Bit ha le prime quattro; Cosmetici / guardaroba
// ha anche la quinta, che cambia il cosmetico indossato.
enum { ROW_UI_COLOR, ROW_EYES, ROW_MOUTH, ROW_COLOR, ROW_COSMETIC };
// Cosmetici disponibili: nessuno finché non arrivano le grafiche degli oggetti (fase B)
#define COSMETIC_COUNT 0

typedef enum {
    S_BOOT,
    S_INFO_1,
    S_INFO_2,
    S_INFO_3,
    S_COLOR,
    S_CONFIRM,
    S_MENU,  // da qui in poi il Bit è già stato creato
    S_PRATICA,
    S_LIBERO,
    S_TEMPO,
    S_ACCORDA,
    S_NEGOZIO,
    S_ACQUISTO,
    S_LIVELLI,
    S_COSMETICI,
    S_LUCE,
    S_SUONO,
} state_t;

// Voci del carosello, nell'ordine delle tavole del designer
typedef enum { M_HOME, M_PRATICA, M_ACCORDA, M_NEGOZIO, M_LIVELLI, M_OPZIONI, M_COSMETICI, MENU_COUNT } menu_t;

typedef struct {
    const lv_image_dsc_t *img;
    int x, y;
} placed_t;

typedef struct {
    round_rect_t rect;  // dove si tocca
    placed_t pressed;   // toppa da mostrare finché il dito è giù
} button_t;

static const placed_t MENU_BASE[MENU_COUNT] = {
    [M_HOME] = {IMG(home, HOME)},
    [M_PRATICA] = {IMG(menu_pratica, MENU_PRATICA)},
    [M_ACCORDA] = {IMG(menu_accorda, MENU_ACCORDA)},
    [M_NEGOZIO] = {IMG(menu_negozio, MENU_NEGOZIO)},
    [M_LIVELLI] = {IMG(menu_livelli, MENU_LIVELLI)},
    [M_OPZIONI] = {IMG(menu_opzioni, MENU_OPZIONI)},
    [M_COSMETICI] = {IMG(menu_cosmetici, MENU_COSMETICI)},
};

// Pulsante sotto l'icona di ogni voce (il Bit e le Impostazioni non ne hanno)
static const button_t MENU_BTN[MENU_COUNT] = {
    [M_PRATICA] = {RECT_MENU_PRATICA_PREMUTO, {IMG(menu_pratica_premuto, MENU_PRATICA_PREMUTO)}},
    [M_ACCORDA] = {RECT_MENU_ACCORDA_PREMUTO, {IMG(menu_accorda_premuto, MENU_ACCORDA_PREMUTO)}},
    [M_NEGOZIO] = {RECT_MENU_NEGOZIO_PREMUTO, {IMG(menu_negozio_premuto, MENU_NEGOZIO_PREMUTO)}},
    [M_LIVELLI] = {RECT_MENU_LIVELLI_PREMUTO, {IMG(menu_livelli_premuto, MENU_LIVELLI_PREMUTO)}},
    [M_COSMETICI] = {RECT_MENU_COSMETICI_PREMUTO, {IMG(menu_cosmetici_premuto, MENU_COSMETICI_PREMUTO)}},
};

// Impostazioni, dall'alto in basso come nelle tavole
enum { OPT_LUCE, OPT_SUONO, OPT_ARRESTO, OPT_RESET, OPT_COUNT };
static const button_t OPT_BTN[OPT_COUNT] = {
    {RECT_OPZIONI_LUCE, {IMG(opzioni_luce, OPZIONI_LUCE)}},
    {RECT_OPZIONI_SUONO, {IMG(opzioni_suono, OPZIONI_SUONO)}},
    {RECT_OPZIONI_ARRESTO, {IMG(opzioni_arresto, OPZIONI_ARRESTO)}},
    {RECT_OPZIONI_RESET, {IMG(opzioni_reset, OPZIONI_RESET)}},
};

static const placed_t INFO_BASE[3] = {{IMG(info_1, INFO_1)}, {IMG(info_2, INFO_2)}, {IMG(info_3, INFO_3)}};
static const button_t INFO_BTN[3] = {
    {RECT_INFO_1_PREMUTO, {IMG(info_1_premuto, INFO_1_PREMUTO)}},
    {RECT_INFO_2_PREMUTO, {IMG(info_2_premuto, INFO_2_PREMUTO)}},
    {RECT_INFO_3_PREMUTO, {IMG(info_3_premuto, INFO_3_PREMUTO)}},
};

// Stesso pulsante OK, nello stesso punto, nella creazione e nei Cosmetici
static const button_t COLOR_OK = {RECT_COSMETICI_OK, {IMG(cosmetici_ok, COSMETICI_OK)}};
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
static const bit_spot_t SPOT_COSMETICI = BIT_SPOT_COSMETICI;
static const bit_spot_t SPOT_HOME = BIT_SPOT_HOME;
static const bit_spot_t SPOT_ACCORDA = BIT_SPOT_ACCORDA;
static const bit_spot_t SPOT_LIBERO = BIT_SPOT_SESSIONE_LIBERO;
static const bit_spot_t SPOT_TEMPO = BIT_SPOT_SESSIONE_TEMPO;
static const uint32_t BIT_COLORS[] = BIT_COLOR_LIST;
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Pratica libera: l'onda segue il microfono (linea piatta nel silenzio). A tempo: il metronomo oscilla.
static const placed_t SILENCE = {IMG(sessione_silenzio, SESSIONE_SILENZIO)};
static const placed_t METRONOME_FRAMES[] = {{NULL}, {IMG(sessione_tempo_1, SESSIONE_TEMPO_1)}};

// Accordatore: base con la lancetta sul rosso, toppe per gli altri stati
static const placed_t TUNER_FRAME[3] = {
    [TUNE_RED] = {NULL},
    [TUNE_YELLOW] = {IMG(accorda_giallo, ACCORDA_GIALLO)},
    [TUNE_GREEN] = {IMG(accorda_verde, ACCORDA_VERDE)},
};

// Livelli: due viste del percorso (caselle 1-3 e 4-6); le toppe riempiono le caselle superate
static const placed_t LEVEL_BASE[2] = {{IMG(livelli_0, LIVELLI_0)}, {IMG(livelli_4, LIVELLI_4)}};
static const placed_t LEVEL_PATCH[8] = {
    {NULL}, {IMG(livelli_1, LIVELLI_1)}, {IMG(livelli_2, LIVELLI_2)}, {IMG(livelli_3, LIVELLI_3)},
    {NULL}, {IMG(livelli_5, LIVELLI_5)}, {IMG(livelli_6, LIVELLI_6)}, {IMG(livelli_7, LIVELLI_7)},
};
#define LEVEL_FRAMES 8
// Livello del Bit (0..6) -> tavola da mostrare
static const uint8_t LEVEL_FRAME[BIT_LEVEL_COUNT] = {0, 1, 2, 3, 5, 6, 7};

// Sottopagine Luce e Suono: tre livelli (slider e sole/altoparlante)
static const placed_t LIGHT_BASE = {IMG(luce_0, LUCE_0)};
static const placed_t LIGHT_PATCH[BIT_SETTING_LEVELS] = {{NULL}, {IMG(luce_1, LUCE_1)}, {IMG(luce_2, LUCE_2)}};
static const placed_t SOUND_BASE = {IMG(suono_0, SUONO_0)};
static const placed_t SOUND_PATCH[BIT_SETTING_LEVELS] = {{NULL}, {IMG(suono_1, SUONO_1)}, {IMG(suono_2, SUONO_2)}};
static const uint8_t BRIGHTNESS[BIT_SETTING_LEVELS] = {30, 65, 100};

// Contatore dei punti
static const lv_image_dsc_t *const DIGITS[10] = DIGITS_INIT;
static const round_rect_t HUD_LIBERO = HUD_PUNTI_SESSIONE_LIBERO;
static const round_rect_t HUD_TEMPO = HUD_PUNTI_SESSIONE_TEMPO_0;
static const round_rect_t HUD_SHOP = HUD_PUNTI_NEGOZIO;

static lv_obj_t *s_scr;
static lv_obj_t *s_base;
static lv_obj_t *s_base_next;  // voce del menu che entra durante lo scorrimento
static lv_obj_t *s_patch;
static lv_obj_t *s_digits[HUD_MAX_DIGITS];
static lv_obj_t *s_bit;
static lv_obj_t *s_eyes;   // figli di s_bit: si muovono con lui
static lv_obj_t *s_mouth;
static lv_obj_t *s_blink;  // copre per un attimo la freccia toccata
static lv_timer_t *s_anim_timer;
static lv_timer_t *s_audio_timer;
static lv_timer_t *s_bit_timer;
static lv_timer_t *s_boot_timer;
static lv_timer_t *s_reset_timer;  // Reset toccato una volta: aspetta la conferma
static const placed_t *s_frames;
static int s_frame_count;
static int s_frame;

static state_t s_state;
static int s_menu;
static int s_bit_frame;
static int s_level_frame;
static const bit_spot_t *s_spot = &SPOT_COLORE;
static const button_t *s_pressed;  // pulsante sotto il dito
static bool s_gesture;             // il tocco è diventato uno swipe

static bit_state_t *st(void)
{
    return bit_game_state();
}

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

static int cycle(int value, int step, int count)
{
    return (value + step + count) % count;
}

// Colore dell'interfaccia e luminosità salvati
static void apply_settings(void)
{
    const bit_state_t *s = st();
    bsp_display_set_accent(s->ui_color ? BIT_COLORS[s->ui_color] : 0);
    bsp_backlight_set(BRIGHTNESS[s->light_level]);
    lv_obj_invalidate(s_scr);
}

/* ---------- Contatore dei punti ---------- */

static void hud_hide(void)
{
    for (int i = 0; i < HUD_MAX_DIGITS; i++) {
        lv_obj_add_flag(s_digits[i], LV_OBJ_FLAG_HIDDEN);
    }
}

// Scrive value nel rettangolo r (quello del "001" delle tavole), allineato a sinistra e in basso
static void hud_show(const round_rect_t *r, uint32_t value)
{
    char text[12];
    int n = lv_snprintf(text, sizeof(text), "%0*lu", HUD_MIN_DIGITS, (unsigned long)value);
    if (n > HUD_MAX_DIGITS) {
        n = HUD_MAX_DIGITS;
        lv_snprintf(text, sizeof(text), "999999");
    }
    for (int i = 0; i < HUD_MAX_DIGITS; i++) {
        if (i >= n) {
            lv_obj_add_flag(s_digits[i], LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        const lv_image_dsc_t *d = DIGITS[text[i] - '0'];
        lv_image_set_src(s_digits[i], d);
        lv_obj_set_pos(s_digits[i], r->x + i * DIGIT_ADVANCE, r->y + r->h - (int)d->header.h);
        lv_obj_remove_flag(s_digits[i], LV_OBJ_FLAG_HIDDEN);
    }
}

/* ---------- Animazioni ---------- */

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
    const bit_state_t *s = st();
    const bit_size_t *size = &BIT_SIZES[s_spot->size];
    const round_rect_t *face = &size->face[s_bit_frame];
    lv_image_set_src(s_bit, size->frames[s_bit_frame]);
    lv_obj_set_style_image_recolor(s_bit, lv_color_hex(BIT_COLORS[s->color]), 0);
    place_center(s_eyes, size->eyes[s->eyes], face->x, face->y);
    place_center(s_mouth, size->mouths[s->mouth], face->w, face->h);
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

static void bit_hide(void)
{
    lv_obj_add_flag(s_bit, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(s_bit_timer);
}

static void bit_timer_cb(lv_timer_t *t)
{
    s_bit_frame = (s_bit_frame + 1) % BIT_FRAME_COUNT;
    bit_refresh();
}

// Accordatore: la lancetta indica l'intonazione (a riposo resta sul rosso).
// Pratica libera: l'onda c'è finché si suona, altrimenti la linea è piatta.
static void audio_timer_cb(lv_timer_t *t)
{
    const bit_audio_state_t a = bit_audio_get();
    const bool note = a.sounding && a.freq_hz > 0;
    if (s_state == S_ACCORDA) {
        set_img(s_patch, note ? &TUNER_FRAME[a.note.tune] : NULL);
    } else if (s_state == S_LIBERO) {
        set_img(s_patch, a.sounding ? NULL : &SILENCE);
    }
}

static void logo_opa_cb(void *obj, int32_t v)
{
    lv_obj_set_style_opa(obj, (lv_opa_t)v, 0);
}

static void boot_next_cb(lv_timer_t *t)
{
    s_boot_timer = NULL;
    lv_obj_set_style_opa(s_base, LV_OPA_COVER, 0);
    if (st()->onboarded) {
        s_menu = M_HOME;
        show(S_MENU);
    } else {
        show(S_INFO_1);
    }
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

// Voce del carosello: la sua icona; sulla prima c'è il Bit grande
static void show_menu(int index)
{
    s_menu = (index + MENU_COUNT) % MENU_COUNT;
    set_img(s_base, &MENU_BASE[s_menu]);
    if (s_menu == M_HOME) {
        bit_place(&SPOT_HOME);
    } else {
        bit_hide();
    }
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
    bit_hide();  // il Bit della prima voce non scorre: ricompare a scorrimento finito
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

/* ---------- Livelli, Luce e Suono ---------- */

static void show_level_frame(int frame)
{
    s_level_frame = frame;
    set_img(s_base, &LEVEL_BASE[frame >= 4]);
    set_img(s_patch, &LEVEL_PATCH[frame]);
}

static void show_setting(void)
{
    const bit_state_t *s = st();
    if (s_state == S_LUCE) {
        set_img(s_base, &LIGHT_BASE);
        set_img(s_patch, &LIGHT_PATCH[s->light_level]);
    } else {
        set_img(s_base, &SOUND_BASE);
        set_img(s_patch, &SOUND_PATCH[s->sound_level]);
    }
}

// Sposta lo slider di Luce o Suono; con wrap il livello riparte dal primo dopo l'ultimo (tasto BOOT)
static void setting_step(int step, bool wrap)
{
    bit_state_t *s = st();
    uint8_t *level = (s_state == S_LUCE) ? &s->light_level : &s->sound_level;
    int v = *level + step;
    if (wrap) {
        v = cycle(*level, step, BIT_SETTING_LEVELS);
    } else if (v < 0 || v >= BIT_SETTING_LEVELS) {
        return;
    }
    *level = (uint8_t)v;
    if (s_state == S_LUCE) {
        bsp_backlight_set(BRIGHTNESS[v]);
    }
    // Il volume si applicherà quando ci sarà l'uscita audio (fase B)
    ESP_LOGI(TAG, "%s: livello %d", s_state == S_LUCE ? "luce" : "suono", v + 1);
    bit_game_changed();
    show_setting();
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
    if (s_reset_timer) {
        lv_timer_delete(s_reset_timer);
        s_reset_timer = NULL;
    }
    lv_timer_pause(s_anim_timer);
    lv_timer_pause(s_audio_timer);
    bit_hide();
    hud_hide();
    bit_audio_listen(state == S_ACCORDA || state == S_LIBERO);
    lv_obj_set_style_opa(s_base, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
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
            set_img(s_base, &(placed_t){IMG(sessione_libero, SESSIONE_LIBERO)});
            set_img(s_patch, &SILENCE);
            lv_timer_resume(s_audio_timer);
            bit_place(&SPOT_LIBERO);
            hud_show(&HUD_LIBERO, st()->points);
            break;
        case S_TEMPO:
            set_img(s_base, &(placed_t){IMG(sessione_tempo_0, SESSIONE_TEMPO_0)});
            start_frames(METRONOME_FRAMES, COUNT(METRONOME_FRAMES), 60000 / METRONOME_BPM);
            bit_place(&SPOT_TEMPO);
            hud_show(&HUD_TEMPO, st()->points);
            break;
        case S_ACCORDA:
            set_img(s_base, &(placed_t){IMG(accorda_rosso, ACCORDA_ROSSO)});
            lv_timer_resume(s_audio_timer);
            bit_place(&SPOT_ACCORDA);
            break;
        case S_NEGOZIO:
            set_img(s_base, &(placed_t){IMG(negozio, NEGOZIO)});
            hud_show(&HUD_SHOP, st()->points);
            break;
        case S_ACQUISTO:
            set_img(s_base, &(placed_t){IMG(acquisto, ACQUISTO)});
            break;
        case S_LIVELLI:
            show_level_frame(LEVEL_FRAME[bit_core_level(st()->points_total)]);
            break;
        case S_COSMETICI:
            // Guardaroba: si cambia l'aspetto scelto alla creazione, più il cosmetico indossato
            set_img(s_base, &(placed_t){IMG(cosmetici, COSMETICI)});
            bit_place(&SPOT_COSMETICI);
            break;
        case S_LUCE:
        case S_SUONO:
            show_setting();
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
        case S_COSMETICI:
        case S_LUCE:
        case S_SUONO:
            show(S_MENU);  // s_menu è ancora la voce da cui si era entrati
            break;
        case S_CONFIRM:
            show(S_COLOR);
            break;
        default:
            break;
    }
}

/* ---------- Scelta dell'aspetto ---------- */

static void blink_end_cb(lv_timer_t *t)
{
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
}

static void hop_cb(void *obj, int32_t v)
{
    lv_obj_set_y(obj, s_spot->y - v);
}

static void arrow_touched(const round_rect_t *arrows, int i)
{
    const round_rect_t *r = &arrows[i];
    lv_obj_set_pos(s_blink, r->x, r->y);
    lv_obj_set_size(s_blink, r->w, r->h);
    lv_obj_remove_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    lv_timer_t *t = lv_timer_create(blink_end_cb, 120, NULL);
    lv_timer_set_repeat_count(t, 1);

    bit_state_t *s = st();
    const int step = (i % 2) ? 1 : -1;
    switch (i / 2) {
        case ROW_COLOR:
            s->color = cycle(s->color, step, COUNT(BIT_COLORS));
            break;
        case ROW_EYES:
            s->eyes = cycle(s->eyes, step, EYES_COUNT);
            break;
        case ROW_MOUTH:
            s->mouth = cycle(s->mouth, step, MOUTH_COUNT);
            break;
        case ROW_UI_COLOR:
            s->ui_color = cycle(s->ui_color, step, COUNT(BIT_COLORS));
            apply_settings();
            break;
        case ROW_COSMETIC:
            if (COSMETIC_COUNT == 0) {
                ESP_LOGI(TAG, "cosmetici: nessun oggetto disponibile per ora");
                return;
            }
            s->accessory = cycle(s->accessory, step, COSMETIC_COUNT + 1);  // 0 = nessuno
            break;
    }
    bit_game_changed();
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
        case S_COSMETICI:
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
            } else if (MENU_BTN[s_menu].pressed.img) {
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

static void reset_timeout_cb(lv_timer_t *t)
{
    s_reset_timer = NULL;
    lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
}

static void option_selected(int option)
{
    switch (option) {
        case OPT_LUCE:
            show(S_LUCE);
            break;
        case OPT_SUONO:
            show(S_SUONO);
            break;
        case OPT_ARRESTO:
            bit_game_save_now();
            bsp_power_off();
            break;
        case OPT_RESET:
            // Non c'è ancora una tavola di conferma per il reset: va toccato due volte di seguito
            if (s_reset_timer) {
                lv_timer_delete(s_reset_timer);
                s_reset_timer = NULL;
                bit_game_reset();
                apply_settings();
                round_ui_restart();
            } else {
                ESP_LOGI(TAG, "Reset: tocca di nuovo entro %d s per cancellare il Bit", RESET_CONFIRM_MS / 1000);
                set_img(s_patch, &OPT_BTN[OPT_RESET].pressed);
                s_reset_timer = lv_timer_create(reset_timeout_cb, RESET_CONFIRM_MS, NULL);
                lv_timer_set_repeat_count(s_reset_timer, 1);
            }
            break;
    }
}

static void button_activated(const button_t *b)
{
    if (b >= INFO_BTN && b < INFO_BTN + 3) {
        show(s_state == S_INFO_3 ? S_COLOR : s_state + 1);
    } else if (b == &COLOR_OK) {
        if (s_state == S_COSMETICI) {
            bit_game_save_now();
            show(S_MENU);
        } else {
            show(S_CONFIRM);
        }
    } else if (b == &CONFIRM_NO) {
        show(S_COLOR);
    } else if (b == &CONFIRM_SI) {
        st()->onboarded = 1;
        bit_game_save_now();
        s_menu = M_HOME;
        show(S_MENU);
    } else if (b == &BUY_NO || b == &BUY_SI) {
        show(S_NEGOZIO);  // l'acquisto vero arriva con la fase B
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
    } else if (b == &MENU_BTN[M_COSMETICI]) {
        show(S_COSMETICI);
    }
}

static void tap(lv_point_t p)
{
    if (s_state == S_COLOR || s_state == S_COSMETICI) {
        const round_rect_t *arrows = (s_state == S_COLOR) ? ARROWS : ARROWS_COSMETICI;
        const int count = (s_state == S_COLOR) ? ARROW_COUNT : ARROW_COSMETICI_COUNT;
        for (int i = 0; i < count; i++) {
            // Zona di tocco un po' più larga della freccia disegnata
            const round_rect_t r = {arrows[i].x - 12, arrows[i].y - 6, arrows[i].w + 24, arrows[i].h + 12};
            if (inside(&r, p)) {
                arrow_touched(arrows, i);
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
    } else if (s_state == S_LUCE || s_state == S_SUONO) {
        // Metà sinistra abbassa, metà destra alza
        setting_step(p.x < LV_HOR_RES / 2 ? -1 : 1, false);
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
    if (button == BSP_BUTTON_BOOT && event == BSP_BUTTON_DOUBLE_CLICK) {
#if CONFIG_BIT_DEMO_TIME
        bit_game_skip_day();  // modalità demo: il giorno dopo
#endif
        return;
    }
    if (event != BSP_BUTTON_CLICK) {
        return;
    }
    if (button == BSP_BUTTON_PWR) {
        back();
    } else if (button == BSP_BUTTON_BOOT) {
        // Scorciatoie: avanti nel primo avvio, voce successiva nel menu, livello successivo nelle sottopagine
        if (s_state >= S_INFO_1 && s_state <= S_INFO_3) {
            show(s_state == S_INFO_3 ? S_COLOR : s_state + 1);
        } else if (s_state == S_COLOR) {
            show(S_CONFIRM);
        } else if (s_state == S_MENU) {
            slide_menu(1);
        } else if (s_state == S_LUCE || s_state == S_SUONO) {
            setting_step(1, true);
        } else if (s_state == S_LIVELLI) {
            show_level_frame((s_level_frame + 1) % LEVEL_FRAMES);  // anteprima di tutte le tavole
        }
    }
}

void round_ui_restart(void)
{
    lv_screen_load(s_scr);
    s_menu = M_HOME;
    show(S_BOOT);
}

void round_ui_create(void)
{
    bit_game_init(DEFAULT_EYES, DEFAULT_MOUTH);
    // Valori salvati da un firmware con meno colori, occhi o bocche: si torna a quelli iniziali
    bit_state_t *s = st();
    if (s->color >= COUNT(BIT_COLORS)) {
        s->color = 0;
    }
    if (s->ui_color >= COUNT(BIT_COLORS)) {
        s->ui_color = 0;
    }
    if (s->eyes >= EYES_COUNT) {
        s->eyes = DEFAULT_EYES;
    }
    if (s->mouth >= MOUTH_COUNT) {
        s->mouth = DEFAULT_MOUTH;
    }
    if (s->light_level >= BIT_SETTING_LEVELS) {
        s->light_level = BIT_SETTING_LEVELS - 1;
    }
    if (s->sound_level >= BIT_SETTING_LEVELS) {
        s->sound_level = 1;
    }

    s_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_scr, lv_color_black(), 0);
    lv_obj_remove_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_GESTURE, NULL);

    s_base = lv_image_create(s_scr);
    s_base_next = lv_image_create(s_scr);
    s_patch = lv_image_create(s_scr);
    for (int i = 0; i < HUD_MAX_DIGITS; i++) {
        s_digits[i] = lv_image_create(s_scr);
        lv_obj_set_style_image_recolor(s_digits[i], lv_color_hex(DIGIT_COLOR), 0);
        lv_obj_set_style_image_recolor_opa(s_digits[i], LV_OPA_COVER, 0);
    }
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
    // Solo lo schermo riceve i tocchi
    lv_obj_t *objs[] = {s_base, s_base_next, s_patch, s_bit, s_blink};
    for (int i = 0; i < COUNT(objs); i++) {
        lv_obj_remove_flag(objs[i], LV_OBJ_FLAG_CLICKABLE);
    }
    for (int i = 0; i < HUD_MAX_DIGITS; i++) {
        lv_obj_remove_flag(s_digits[i], LV_OBJ_FLAG_CLICKABLE);
    }

    s_anim_timer = lv_timer_create(anim_timer_cb, 300, NULL);
    lv_timer_pause(s_anim_timer);
    s_audio_timer = lv_timer_create(audio_timer_cb, AUDIO_MS, NULL);
    lv_timer_pause(s_audio_timer);
    s_bit_timer = lv_timer_create(bit_timer_cb, BIT_FRAME_MS, NULL);
    lv_timer_pause(s_bit_timer);
    apply_settings();
    round_ui_restart();
}
