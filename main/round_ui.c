// Interfaccia del designer per il display rotondo 466x466, ricostruita dalle tavole di assets/interfacce.svg:
//   logo -> tre pop-up INFO -> creazione del Bit -> "Sei sicuro?" -> carosello
//   (il Bit, Pratica, Accorda, Livelli, Negozio) e le loro schermate.
// Le Impostazioni si aprono sempre con uno swipe dall'alto verso il basso, come una tendina che scende
// sopra la schermata; da lì si entra anche nei Cosmetici.
// Dopo il primo avvio (stato salvato in NVS da bit_game) si parte direttamente dal Bit.
//
// Regole del gioco in components/bit_core (vedi docs/SPECIFICHE.md, "Regole in vigore").
// Ogni schermata è un'immagine di base; pulsanti premuti e fotogrammi sono "toppe" disegnate sopra.
// Immagini, posizioni e zone di tocco escono da tools/estrai_interfacce.py (assets/round/, round_layout.h).
// Swipe a destra torna indietro. PWR: clic = schermo spento/acceso, tenuto 5 s = spegnimento.

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "lvgl.h"
#include "sdkconfig.h"

#include "bsp.h"
#include "bit_assets.h"
#include "bit_audio.h"
#include "bit_game.h"
#include "bit_view.h"
#include "round_layout.h"
#include "round_ui.h"
#include "ui_font.h"

// Immagine con la sua posizione sullo schermo: IMG(nome, NOME)
#define IMG(l, u) &img_##l, POS_##u

#define SLIDE_MS         260     // scorrimento tra le voci del menu
#define DROP_MS          260     // discesa della tendina delle impostazioni
#define AUDIO_MS         80      // ogni quanto accordatore e sessione leggono l'analisi del suono
#define HUD_MIN_DIGITS   3       // il contatore mostra almeno tre cifre, come "001" nelle tavole
#define HUD_MAX_DIGITS   6
#define SCREEN_OFF_MS    (3 * 60 * 1000)  // schermo spento dopo 3 minuti senza tocchi
#define TOP_EDGE_PX      110     // lo swipe verso il basso che parte da qui apre le impostazioni
#define BPM_MIN          40
#define BPM_MAX          208
#define BPM_STEP         5
#define LABEL_COUNT      10
#define ORANGE           0xF48100
#define GREY_ITEM        0x7A7A7A

static const char *TAG = "round_ui";

// File di frecce, dall'alto in basso. La creazione ha le prime quattro; i Cosmetici anche la quinta.
enum { ROW_UI_COLOR, ROW_EYES, ROW_MOUTH, ROW_COLOR, ROW_ITEM };

typedef enum {
    S_BOOT,
    S_INFO_1,
    S_INFO_2,
    S_INFO_3,
    S_COLOR,
    S_CONFIRM,
    S_MENU,  // da qui in poi il Bit è già stato creato
    S_PRATICA,
    S_METRONOME,
    S_LIBERO,
    S_TEMPO,
    S_SUMMARY,
    S_ACCORDA,
    S_LIVELLI,
    S_NEGOZIO,
    S_COSMETICI,
    S_OPZIONI,
    S_LUCE,
    S_SUONO,
    S_DIALOG,
} state_t;

// Voci del carosello, nell'ordine indicato dal designer
typedef enum { M_HOME, M_PRATICA, M_ACCORDA, M_LIVELLI, M_NEGOZIO, MENU_COUNT } menu_t;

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
    [M_LIVELLI] = {IMG(menu_livelli, MENU_LIVELLI)},
    [M_NEGOZIO] = {IMG(menu_negozio, MENU_NEGOZIO)},
};

// Icona di ogni voce, separata dal suo pulsante: salta su e giù di un pixel del suo disegno
static const placed_t MENU_ICON[MENU_COUNT] = {
    [M_PRATICA] = {IMG(icona_pratica, ICONA_PRATICA)},
    [M_ACCORDA] = {IMG(icona_accorda, ICONA_ACCORDA)},
    [M_LIVELLI] = {IMG(icona_livelli, ICONA_LIVELLI)},
    [M_NEGOZIO] = {IMG(icona_negozio, ICONA_NEGOZIO)},
};
// A tempo con il Bit: lui cambia fotogramma ogni 200 ms e dondola in 4 fotogrammi; l'icona sta
// su per due fotogrammi e giù per altri due
#define ICON_BOB_MS 400

// Pulsante sotto l'icona di ogni voce (il Bit non ne ha: si tocca lui)
static const button_t MENU_BTN[MENU_COUNT] = {
    [M_PRATICA] = {RECT_MENU_PRATICA_PREMUTO, {IMG(menu_pratica_premuto, MENU_PRATICA_PREMUTO)}},
    [M_ACCORDA] = {RECT_MENU_ACCORDA_PREMUTO, {IMG(menu_accorda_premuto, MENU_ACCORDA_PREMUTO)}},
    [M_LIVELLI] = {RECT_MENU_LIVELLI_PREMUTO, {IMG(menu_livelli_premuto, MENU_LIVELLI_PREMUTO)}},
    [M_NEGOZIO] = {RECT_MENU_NEGOZIO_PREMUTO, {IMG(menu_negozio_premuto, MENU_NEGOZIO_PREMUTO)}},
};

// Impostazioni: la tavola ha quattro pulsanti (Luce, Suono, Arresto, Reset); il firmware ne ritaglia uno
// per riga e aggiunge Cosmetici, con la cornice di Luce e il testo scritto dal firmware. Le righe sono un
// po' più vicine che nella tavola, così cinque pulsanti stanno nel cerchio sotto la batteria.
enum { OPT_LUCE, OPT_SUONO, OPT_COSMETICI, OPT_ARRESTO, OPT_RESET, OPT_COUNT };
#define OPT_TOP          74      // prima riga, sotto la batteria
#define OPT_STEP         70      // da una riga alla successiva (nella tavola 76)
#define OPT_TEXT_INSET   10      // cornice del pulsante, attorno alla scritta
static const placed_t OPT_BASE = {IMG(menu_opzioni, MENU_OPZIONI)};
static const button_t OPT_SRC[OPT_COUNT] = {
    [OPT_LUCE] = {RECT_OPZIONI_LUCE, {IMG(opzioni_luce, OPZIONI_LUCE)}},
    [OPT_SUONO] = {RECT_OPZIONI_SUONO, {IMG(opzioni_suono, OPZIONI_SUONO)}},
    [OPT_COSMETICI] = {RECT_OPZIONI_LUCE, {IMG(opzioni_luce, OPZIONI_LUCE)}},
    [OPT_ARRESTO] = {RECT_OPZIONI_ARRESTO, {IMG(opzioni_arresto, OPZIONI_ARRESTO)}},
    [OPT_RESET] = {RECT_OPZIONI_RESET, {IMG(opzioni_reset, OPZIONI_RESET)}},
};
static button_t OPT_BTN[OPT_COUNT];  // le stesse righe alla loro posizione nella tendina (round_ui_create)

static const placed_t INFO_BASE[3] = {{IMG(info_1, INFO_1)}, {IMG(info_2, INFO_2)}, {IMG(info_3, INFO_3)}};
static const button_t INFO_BTN[3] = {
    {RECT_INFO_1_PREMUTO, {IMG(info_1_premuto, INFO_1_PREMUTO)}},
    {RECT_INFO_2_PREMUTO, {IMG(info_2_premuto, INFO_2_PREMUTO)}},
    {RECT_INFO_3_PREMUTO, {IMG(info_3_premuto, INFO_3_PREMUTO)}},
};

// Pulsante OK dei Cosmetici; nella creazione (prima costruzione.svg) è un po' spostato
static const button_t COSM_OK = {RECT_COSMETICI_OK, {IMG(cosmetici_ok, COSMETICI_OK)}};
static const round_point_t OK_SHIFT = {COLORE_OK_SHIFT};
static button_t COLOR_OK;  // = COSM_OK spostato di OK_SHIFT (preparato in round_ui_create)
static const button_t CONFIRM_NO = {RECT_CONFERMA_NO, {IMG(conferma_no, CONFERMA_NO)}};
static const button_t CONFIRM_SI = {RECT_CONFERMA_SI, {IMG(conferma_si, CONFERMA_SI)}};
static const button_t DLG_NO = {RECT_ACQUISTO_NO, {IMG(acquisto_no, ACQUISTO_NO)}};
static const button_t DLG_SI = {RECT_ACQUISTO_SI, {IMG(acquisto_si, ACQUISTO_SI)}};
static const button_t PRATICA_LIBERO = {RECT_PRATICA_LIBERO, {IMG(pratica_libero, PRATICA_LIBERO)}};
static const button_t PRATICA_TEMPO = {RECT_PRATICA_TEMPO, {IMG(pratica_tempo, PRATICA_TEMPO)}};

static const round_rect_t ARROWS[ARROW_COUNT] = ARROWS_INIT;
static const round_rect_t ARROWS_COSM[ARROW_COSMETICI_COUNT] = ARROWS_COSMETICI_INIT;
static const round_rect_t SHOP_ROWS[SHOP_ROW_COUNT] = SHOP_ROWS_INIT;
static const round_point_t SHOP_SLOTS[SHOP_ROW_COUNT] = SHOP_SLOTS_INIT;

// Dove sta il Bit in ogni schermata: posizione e dimensione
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

// Onda sonora sotto il Bit (libero e a tempo): nel silenzio la linea è piatta e ferma; quando si suona
// l'onda entra da destra e scorre verso sinistra a scatti di un pixel del disegno, ripetendosi; quando il
// suono finisce esce a sinistra e torna la linea piatta. A tempo, in più, il metronomo oscilla.
typedef struct {
    round_rect_t area;          // zona in cui scorre: larga quanto una piastrella dell'onda
    int flat_y;                 // riga della linea piatta dentro la zona
    const lv_image_dsc_t *wave, *flat;
    placed_t left, right;       // estremità smussate, ferme ai lati
} wave_t;
static const wave_t WAVE_FREE = {WAVE_LIBERO, WAVE_LIBERO_FLAT_Y, &img_onda_libero, &img_onda_piatta_libero,
                                 {IMG(onda_sx_libero, ONDA_SX_LIBERO)}, {IMG(onda_dx_libero, ONDA_DX_LIBERO)}};
static const wave_t WAVE_BEAT = {WAVE_TEMPO, WAVE_TEMPO_FLAT_Y, &img_onda_tempo, &img_onda_piatta_tempo,
                                 {IMG(onda_sx_tempo, ONDA_SX_TEMPO)}, {IMG(onda_dx_tempo, ONDA_DX_TEMPO)}};
#define WAVE_MS        80    // un passo ogni 80 ms
#define WAVE_HOLD_MS   250   // il suono "c'è" ancora per un attimo dopo l'ultimo blocco sonoro
static const placed_t METRONOME_SWING = {IMG(sessione_tempo_1, SESSIONE_TEMPO_1)};
static const uint8_t METERS[] = {2, 3, 4, 6};  // battiti per misura: 2/4, 3/4, 4/4, 6/8

// Accordatore: base con la lancetta sul rosso, toppe per gli altri stati
static const placed_t TUNER_YELLOW = {IMG(accorda_giallo, ACCORDA_GIALLO)};
static const placed_t TUNER_GREEN = {IMG(accorda_verde, ACCORDA_VERDE)};
static const uint16_t REFERENCES[] = {440, 432, 430};
static const char *const STRING_NAMES[6] = {"MI", "LA", "RE", "SOL", "SI", "MI"};

// Livelli: due disegni del percorso che si alternano (caselle 1-3, 4-6, 7-9...); le toppe riempiono
// le caselle superate. I numeri delle caselle li scrive il firmware.
static const placed_t LEVEL_BASE[2] = {{IMG(livelli_0, LIVELLI_0)}, {IMG(livelli_4, LIVELLI_4)}};
static const placed_t LEVEL_PATCH[8] = {
    {NULL}, {IMG(livelli_1, LIVELLI_1)}, {IMG(livelli_2, LIVELLI_2)}, {IMG(livelli_3, LIVELLI_3)},
    {NULL}, {IMG(livelli_5, LIVELLI_5)}, {IMG(livelli_6, LIVELLI_6)}, {IMG(livelli_7, LIVELLI_7)},
};
static const round_point_t LEVEL_SLOTS[2][3] = {LEVEL_SLOTS_A, LEVEL_SLOTS_B};
static const round_point_t LEVEL_TEXT[2] = {LEVEL_TEXT_A, LEVEL_TEXT_B};
static const lv_image_dsc_t *const LEVEL_EMPTY[10] = LEVEL_DIGITS_EMPTY;
static const lv_image_dsc_t *const LEVEL_FULL[10] = LEVEL_DIGITS_FULL;

// Luce e Suono: icona per terzo dello slider
static const placed_t LIGHT_ICON[3] = {{IMG(luce_icona_0, LUCE_ICONA_0)}, {IMG(luce_icona_1, LUCE_ICONA_1)},
                                       {IMG(luce_icona_2, LUCE_ICONA_2)}};
static const placed_t SOUND_ICON[3] = {{IMG(suono_icona_0, SUONO_ICONA_0)}, {IMG(suono_icona_1, SUONO_ICONA_1)},
                                       {IMG(suono_icona_2, SUONO_ICONA_2)}};
static const round_point_t SLIDER_EMPTY_POS = {POS_SLIDER_VUOTO};
static const round_point_t SLIDER_FULL_POS = {POS_SLIDER_PIENO};
static const round_point_t SLIDER_KNOB_POS = {POS_SLIDER_CURSORE};

// Contatore dei punti
static const lv_image_dsc_t *const DIGITS[10] = DIGITS_INIT;
static const round_rect_t HUD_LIBERO = HUD_PUNTI_SESSIONE_LIBERO;
static const round_rect_t HUD_TEMPO = HUD_PUNTI_SESSIONE_TEMPO_0;
static const round_rect_t HUD_SHOP = HUD_PUNTI_NEGOZIO;
static const round_rect_t DLG_TEXT = DIALOG_TEXT;
static const round_rect_t DLG_BUTTONS = DIALOG_BUTTONS;

static lv_obj_t *s_scr;
static lv_obj_t *s_base;
static lv_obj_t *s_base_next;  // voce del menu che entra durante lo scorrimento
static lv_obj_t *s_icon;       // icona della voce del menu
static lv_obj_t *s_icon_next;  // icona della voce che entra durante lo scorrimento
static lv_timer_t *s_icon_timer;
static bool s_icon_up;
static lv_obj_t *s_patch;
static lv_obj_t *s_digits[HUD_MAX_DIGITS];
static lv_obj_t *s_items[SHOP_ROW_COUNT];
static lv_obj_t *s_level_digits[3][2];
static lv_obj_t *s_slider_empty;
static lv_obj_t *s_slider_clip;  // mostra solo la parte piena a sinistra del cursore
static lv_obj_t *s_slider_full;
static lv_obj_t *s_slider_knob;
static lv_obj_t *s_arrows[ARROW_COSMETICI_COUNT];  // frecce della creazione, dei Cosmetici, del metronomo
static lv_obj_t *s_button;       // pulsante con il testo scritto dal firmware (grafica del pulsante OK)
static lv_obj_t *s_labels[LABEL_COUNT];
static lv_obj_t *s_wave_clip;    // zona dell'onda: mostra solo le piastrelle dentro
static lv_obj_t *s_wave_tiles[3];
static lv_obj_t *s_wave_ends[2];
static lv_timer_t *s_wave_timer;
#define BATT_Y      30   // batteria in cima, sopra la tendina delle impostazioni
#define BATT_W      70
#define BATT_H      36
#define BATT_LINE   5    // spessore del contorno, come i pulsanti delle tavole
#define BATT_STEP   5    // il riempimento cresce a quadretti
#define BATT_INNER  (BATT_W - 4 * BATT_LINE)
static lv_obj_t *s_opt;          // tendina delle impostazioni: righe dei pulsanti e batteria, si muove tutta insieme
static lv_obj_t *s_cosm_pressed; // Cosmetici premuto: la scritta nera sul pieno arancione
static lv_obj_t *s_batt;         // batteria nelle impostazioni (contorno, polo, riempimento, percentuale)
static lv_obj_t *s_batt_fill;
static lv_obj_t *s_batt_label;
static lv_timer_t *s_batt_timer;
static lv_obj_t *s_blink;        // copre per un attimo la freccia toccata
static lv_obj_t *s_cover[2];     // rettangoli neri che nascondono parti di una tavola
static lv_timer_t *s_audio_timer;
static lv_timer_t *s_minute_timer;
static lv_timer_t *s_metro_timer;
static lv_timer_t *s_boot_timer;

static state_t s_state;
static int s_menu;
static const button_t *s_pressed;  // pulsante sotto il dito
static bool s_gesture;             // il tocco è diventato uno swipe
static lv_point_t s_press_pt;      // dove è iniziato il tocco
static bool s_dragging;            // si sta trascinando lo slider
static bool s_screen_off;
static state_t s_settings_return;  // dove tornare chiudendo le impostazioni

/* ---------- Utilità ---------- */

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

// Nasconde un rettangolo della tavola sotto un riquadro nero
static void cover(int i, const round_rect_t *r)
{
    lv_obj_set_pos(s_cover[i], r->x, r->y);
    lv_obj_set_size(s_cover[i], r->w, r->h);
    lv_obj_remove_flag(s_cover[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_cover[i]);
}

static bool inside(const round_rect_t *r, lv_point_t p)
{
    return p.x >= r->x && p.x < r->x + r->w && p.y >= r->y && p.y < r->y + r->h;
}

static int cycle(int value, int step, int count)
{
    return (value + step + count) % count;
}

static bool is_dead(void)
{
    return bit_core_health(st()) == BIT_HEALTH_DEAD;
}

static void show(state_t state);

// Testo centrato in (cx, cy), largo al massimo w. i = quale etichetta usare.
static void text_at(int i, ui_font_t font, int cx, int cy, int w, const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    lv_obj_t *l = s_labels[i];
    lv_obj_set_style_text_font(l, ui_font(font), 0);
    lv_obj_set_style_text_color(l, lv_color_hex(ORANGE), 0);
    lv_obj_set_width(l, w);
    lv_label_set_text(l, buf);
    lv_obj_update_layout(l);
    lv_obj_set_pos(l, cx - w / 2, cy - lv_obj_get_height(l) / 2);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(l);
    if (s_opt && lv_anim_get(s_opt, NULL)) {
        lv_obj_move_foreground(s_opt);  // la tendina che si muove resta sopra le scritte della schermata
    }
}

// Colore dell'interfaccia, luminosità, volume e La di riferimento salvati
static void apply_settings(void)
{
    const bit_state_t *s = st();
    bsp_display_set_accent(s->ui_color ? BIT_COLORS[s->ui_color] : 0);
    if (!s_screen_off) {
        bsp_backlight_set(5 + s->light * 95 / 100);
    }
    bit_audio_set_volume(s->volume);
    bit_audio_set_reference(s->ref_hz);
    lv_obj_invalidate(s_scr);
}

/* ---------- Frecce e pulsante con testo ---------- */

// Frecce dove le ha disegnate il designer: a sinistra quelle pari, a destra quelle dispari
static void show_arrows(const round_rect_t *arrows, int count)
{
    for (int i = 0; i < count; i++) {
        set_img(s_arrows[i], &(placed_t){i % 2 ? &img_freccia_dx : &img_freccia_sx, arrows[i].x, arrows[i].y});
    }
}

static void arrow_at(int i, bool right, int cx, int cy)
{
    const lv_image_dsc_t *img = right ? &img_freccia_dx : &img_freccia_sx;
    set_img(s_arrows[i], &(placed_t){img, cx - img->header.w / 2, cy - img->header.h / 2});
}

// Un pulsante per schermata, con la grafica del pulsante OK e il testo in 8-bit Arcade (15 pt)
static struct {
    bool on;
    bool pressed;
    int label;
    round_rect_t rect;
} s_tbtn;

static void text_at(int i, ui_font_t font, int cx, int cy, int w, const char *fmt, ...);

static void text_button(int label, int cx, int cy, const char *text)
{
    const int w = img_pulsante.header.w, h = img_pulsante.header.h;
    s_tbtn = (typeof(s_tbtn)){.on = true, .label = label, .rect = {(cx - w / 2) & ~1, (cy - h / 2) & ~1, w, h}};
    set_img(s_button, &(placed_t){&img_pulsante, s_tbtn.rect.x, s_tbtn.rect.y});
    text_at(label, UI_FONT_TITLE, s_tbtn.rect.x + w / 2, s_tbtn.rect.y + h / 2, w, "%s", text);
}

// Premuto: pieno arancione con il testo nero, come il pulsante OK delle tavole
static void text_button_press(bool pressed)
{
    s_tbtn.pressed = pressed;
    lv_image_set_src(s_button, pressed ? &img_pulsante_premuto : &img_pulsante);
    lv_obj_set_style_text_color(s_labels[s_tbtn.label], lv_color_hex(pressed ? 0x000000 : ORANGE), 0);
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
    int n = snprintf(text, sizeof(text), "%0*lu", HUD_MIN_DIGITS, (unsigned long)value);
    if (n > HUD_MAX_DIGITS) {
        n = snprintf(text, sizeof(text), "999999");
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

/* ---------- Finestra di dialogo (tavola 39 con il testo scritto dal firmware) ---------- */

typedef void (*dialog_cb_t)(void);
static struct {
    char text[112];
    bool question;      // con i pulsanti SÌ / NO; altrimenti si chiude toccando
    dialog_cb_t on_yes;
    state_t back;       // schermata a cui tornare
} s_dlg;

static void dialog(state_t back, bool question, dialog_cb_t on_yes, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_dlg.text, sizeof(s_dlg.text), fmt, ap);
    va_end(ap);
    s_dlg.question = question;
    s_dlg.on_yes = on_yes;
    s_dlg.back = back;
    show(S_DIALOG);
}

/* ---------- Logo ---------- */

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

static void bit_place(const bit_spot_t *spot)
{
    bit_view_show(spot->x, spot->y, spot->size);
}

// Icona su e giù a scatti, come la pixel art del Bit
static void icon_timer_cb(lv_timer_t *t)
{
    s_icon_up = !s_icon_up;
    lv_obj_set_y(s_icon, MENU_ICON[s_menu].y - (s_icon_up ? MENU_ICON_BOB : 0));
}

// Voce del carosello: icona e pulsante; sulla prima c'è il Bit grande
static void show_menu(int index)
{
    s_menu = (index + MENU_COUNT) % MENU_COUNT;
    set_img(s_base, &MENU_BASE[s_menu]);
    set_img(s_icon, &MENU_ICON[s_menu]);
    s_icon_up = false;
    if (MENU_ICON[s_menu].img) {
        lv_timer_reset(s_icon_timer);
        lv_timer_resume(s_icon_timer);
    } else {
        lv_timer_pause(s_icon_timer);
    }
    if (s_menu == M_HOME) {
        bit_place(&SPOT_HOME);
    } else {
        bit_view_hide();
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
    lv_obj_set_x(s_icon, MENU_ICON[s_menu].x - s_slide_dir * t);
    lv_obj_set_x(s_icon_next, MENU_ICON[s_slide_to].x + s_slide_dir * (LV_HOR_RES - t));
}

static void slide_done(lv_anim_t *a)
{
    lv_obj_add_flag(s_base_next, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_icon_next, LV_OBJ_FLAG_HIDDEN);
    show_menu(s_slide_to);
}

static void slide_menu(int dir)
{
    if (lv_anim_get(s_base_next, NULL)) {
        return;  // scorrimento già in corso
    }
    s_slide_dir = dir;
    s_slide_to = (s_menu + dir + MENU_COUNT) % MENU_COUNT;
    bit_view_hide();  // il Bit della prima voce non scorre: ricompare a scorrimento finito
    set_img(s_base_next, &MENU_BASE[s_slide_to]);
    set_img(s_icon_next, &MENU_ICON[s_slide_to]);
    lv_timer_pause(s_icon_timer);
    lv_obj_set_y(s_icon, MENU_ICON[s_menu].y);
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

static void drop_cb(void *obj, int32_t y)
{
    lv_obj_set_y(obj, y);
}

/* ---------- Onda sonora ---------- */

enum { TILE_FLAT, TILE_WAVE };
static struct {
    const wave_t *w;
    int pos;            // scorrimento dentro la prima piastrella, 0..larghezza
    uint8_t kind[3];    // piastrelle visibili, da sinistra
    bool moving;
    bool sound;
    uint32_t last_sound;
} s_wave;

static void wave_draw(void)
{
    const int tw = s_wave.w->area.w;
    for (int i = 0; i < 3; i++) {
        lv_obj_t *t = s_wave_tiles[i];
        if (s_wave.kind[i] == TILE_WAVE) {
            lv_image_set_src(t, s_wave.w->wave);
            lv_obj_set_pos(t, i * tw - s_wave.pos, 0);
        } else {
            lv_image_set_src(t, s_wave.w->flat);
            lv_obj_set_pos(t, i * tw - s_wave.pos, s_wave.w->flat_y);
        }
    }
}

static void wave_show(const wave_t *w)
{
    s_wave = (typeof(s_wave)){.w = w};
    lv_obj_set_pos(s_wave_clip, w->area.x, w->area.y);
    lv_obj_set_size(s_wave_clip, w->area.w, w->area.h);
    lv_obj_remove_flag(s_wave_clip, LV_OBJ_FLAG_HIDDEN);
    set_img(s_wave_ends[0], &w->left);
    set_img(s_wave_ends[1], &w->right);
    wave_draw();
    lv_timer_resume(s_wave_timer);
}

static void wave_hide(void)
{
    lv_obj_add_flag(s_wave_clip, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_wave_ends[0], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_wave_ends[1], LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(s_wave_timer);
}

// C'è suono? (dall'analisi del microfono, ogni AUDIO_MS)
static void wave_sound(bool sounding)
{
    const uint32_t now = lv_tick_get();
    if (sounding) {
        s_wave.last_sound = now;
        if (!s_wave.moving) {
            // Linea piatta ferma: l'onda entra subito da destra
            s_wave.pos = 0;
            s_wave.kind[0] = TILE_FLAT;
            s_wave.kind[1] = s_wave.kind[2] = TILE_WAVE;
            s_wave.moving = true;
        }
    }
    s_wave.sound = sounding || (now - s_wave.last_sound) < WAVE_HOLD_MS;
}

// Un passo verso sinistra; le piastrelle che entrano sono onda se c'è suono, linea piatta se no
static void wave_timer_cb(lv_timer_t *t)
{
    if (!s_wave.moving) {
        return;
    }
    s_wave.pos += WAVE_STEP;
    if (s_wave.pos >= s_wave.w->area.w) {
        s_wave.pos -= s_wave.w->area.w;
        s_wave.kind[0] = s_wave.kind[1];
        s_wave.kind[1] = s_wave.kind[2];
        s_wave.kind[2] = s_wave.sound ? TILE_WAVE : TILE_FLAT;
    }
    // Si vedono la prima piastrella e, se la zona è spostata, la seconda
    if (!s_wave.sound && s_wave.kind[0] == TILE_FLAT && (s_wave.pos == 0 || s_wave.kind[1] == TILE_FLAT)) {
        // L'onda è uscita a sinistra: linea piatta e ferma
        s_wave.moving = false;
        s_wave.pos = 0;
        s_wave.kind[0] = TILE_FLAT;
    }
    wave_draw();
}

/* ---------- Batteria (nelle impostazioni) ---------- */

static void battery_update(lv_timer_t *t)
{
    // Media di qualche lettura: l'ADC è rumoroso
    int sum = 0, n = 0;
    for (int i = 0; i < 8; i++) {
        const int mv = bsp_battery_mv();
        if (mv > 0) {
            sum += mv;
            n++;
        }
    }
    if (!n) {
        lv_obj_set_width(s_batt_fill, 0);
        lv_label_set_text(s_batt_label, "--");
        return;
    }
    const int percent = bit_core_battery_percent(sum / n);
    int fill = percent * BATT_INNER / 100 / BATT_STEP * BATT_STEP;
    if (percent > 0 && fill < BATT_STEP) {
        fill = BATT_STEP;  // finché c'è carica si vede almeno un quadretto
    }
    lv_obj_set_width(s_batt_fill, fill);
    lv_label_set_text_fmt(s_batt_label, "%d%%", percent);
}

static void battery_show(void)
{
    battery_update(NULL);
    lv_obj_remove_flag(s_batt, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_batt);
    lv_timer_resume(s_batt_timer);
}

/* ---------- Sessione di pratica ---------- */

static struct {
    bool tempo;              // a tempo, con il metronomo
    uint32_t start;          // lv_tick dell'inizio
    uint16_t minutes, valid, streak, best;
    uint32_t points;
    bit_listen_t total;
    bool goal;               // obiettivo raggiunto in questa sessione
    uint8_t level_start;
    int beat;
} s_sess;

static void session_start(bool tempo)
{
    bit_listen_t discard;
    memset(&s_sess, 0, sizeof(s_sess));
    s_sess.tempo = tempo;
    s_sess.start = lv_tick_get();
    s_sess.level_start = bit_core_level(st()->points_total);
    s_sess.beat = -1;
    bit_audio_take_stats(&discard);
    lv_timer_set_period(s_minute_timer, bit_game_minute_ms());
    lv_timer_reset(s_minute_timer);
    lv_timer_resume(s_minute_timer);
    ESP_LOGI(TAG, "sessione %s iniziata", tempo ? "a tempo" : "libera");
}

static void session_hud(void)
{
    hud_show(s_sess.tempo ? &HUD_TEMPO : &HUD_LIBERO, st()->points);
}

// Fine di un minuto di pratica: vale? punti, obiettivo e livello
static void minute_cb(lv_timer_t *t)
{
    bit_listen_t m;
    bit_audio_take_stats(&m);
    s_sess.minutes++;
    s_sess.total.blocks += m.blocks;
    s_sess.total.sounding += m.sounding;
    s_sess.total.pitched += m.pitched;
    s_sess.total.in_tune += m.in_tune;
    const bool valid = bit_core_minute_valid(&m) && !is_dead();
    ESP_LOGI(TAG, "minuto %u: %s (suonato %lu/%lu, intonato %lu/%lu)", s_sess.minutes, valid ? "valido" : "non valido",
             (unsigned long)m.sounding, (unsigned long)m.blocks, (unsigned long)m.in_tune, (unsigned long)m.pitched);
    if (!valid) {
        s_sess.streak = 0;
        return;
    }
    const uint32_t points = s_sess.tempo ? BIT_POINTS_TEMPO : BIT_POINTS_FREE;
    const uint8_t level_before = bit_core_level(st()->points_total);
    s_sess.valid++;
    s_sess.streak++;
    if (s_sess.streak > s_sess.best) {
        s_sess.best = s_sess.streak;
    }
    s_sess.points += points;
    const bool goal = bit_core_add_minute(st(), points, s_sess.streak);
    s_sess.goal |= goal;
    bit_game_changed();
    session_hud();
    bit_view_hop();
    const uint8_t level = bit_core_level(st()->points_total);
    if (goal) {
        ESP_LOGI(TAG, "obiettivo del giorno raggiunto: %u minuti di fila", s_sess.streak);
        bit_audio_play(BIT_SOUND_GOAL);
    } else if (level > level_before) {
        ESP_LOGI(TAG, "livello %u", level);
        bit_audio_play(BIT_SOUND_LEVEL);
    } else {
        bit_audio_play(BIT_SOUND_COIN);
    }
}

// Metronomo: un colpo a ogni battito, accentato sul primo della misura; il pendolo oscilla
static void metro_cb(lv_timer_t *t)
{
    s_sess.beat = (s_sess.beat + 1) % st()->beats;
    bit_audio_play(s_sess.beat == 0 ? BIT_SOUND_TICK_ACCENT : BIT_SOUND_TICK);
    set_img(s_patch, (s_sess.beat % 2) ? &METRONOME_SWING : NULL);
}

// Accordatore e sessione leggono l'ultima analisi del suono
static void audio_timer_cb(lv_timer_t *t)
{
    const bit_audio_state_t a = bit_audio_get();
    const bool note = a.sounding && a.freq_hz > 0;
    if (s_state == S_ACCORDA) {
        // Nel silenzio la lancetta sta sul giallo (tavola 36); stonato rosso, quasi giallo, intonato verde
        const tune_t tune = note ? a.note.tune : TUNE_YELLOW;
        set_img(s_patch, tune == TUNE_GREEN ? &TUNER_GREEN : tune == TUNE_YELLOW ? &TUNER_YELLOW : NULL);
        bit_view_set_expression(tune == TUNE_GREEN ? BIT_EXPR_HAPPY
                                : tune == TUNE_RED ? BIT_EXPR_ANGRY
                                                   : BIT_EXPR_SAD);
        if (note) {
            text_at(1, UI_FONT_TEXT, SPOT_ACCORDA.x + 85, 372, 200, "%d  %s", 6 - a.note.string,
                    STRING_NAMES[a.note.string]);
        } else {
            lv_obj_add_flag(s_labels[1], LV_OBJ_FLAG_HIDDEN);
        }
    } else if (s_state == S_LIBERO || s_state == S_TEMPO) {
        wave_sound(a.sounding);
    }
}

// Fine della sessione: si fermano ascolto e timer, i dati restano per il riepilogo
static void session_end(void)
{
    lv_timer_pause(s_minute_timer);
    lv_timer_pause(s_metro_timer);
    bit_audio_listen(false);
    bit_game_changed();
    ESP_LOGI(TAG, "sessione finita: %u minuti validi su %u, %lu punti", s_sess.valid, s_sess.minutes,
             (unsigned long)s_sess.points);
}

static void show_summary(void)
{
    const uint32_t secs = lv_tick_elaps(s_sess.start) / 1000;
    const bit_state_t *s = st();
    const unsigned tune = s_sess.total.pitched ? s_sess.total.in_tune * 100 / s_sess.total.pitched : 0;
    const int cx = LV_HOR_RES / 2;
    text_at(0, UI_FONT_TITLE, cx, 86, 320, "RIEPILOGO");
    text_at(1, UI_FONT_TEXT, cx, 140, 380, "Durata %lu:%02lu", (unsigned long)(secs / 60), (unsigned long)(secs % 60));
    text_at(2, UI_FONT_TEXT, cx, 176, 380, "Minuti validi %u su %u", s_sess.valid, s_sess.minutes);
    text_at(3, UI_FONT_TEXT, cx, 212, 380, "Note intonate %u%%", tune);
    text_at(4, UI_FONT_TEXT, cx, 248, 380, "Punti +%lu", (unsigned long)s_sess.points);
    if (s->best_today >= s->goal_minutes) {
        text_at(5, UI_FONT_TEXT, cx, 284, 380, "Obiettivo raggiunto!");
    } else {
        text_at(5, UI_FONT_TEXT, cx, 284, 380, "Obiettivo %u/%u min", s->best_today, s->goal_minutes);
    }
    const uint8_t level = bit_core_level(s->points_total);
    if (level > s_sess.level_start) {
        text_at(6, UI_FONT_TEXT, cx, 320, 380, "Livello %u (+%u)", level, level - s_sess.level_start);
    } else {
        text_at(6, UI_FONT_TEXT, cx, 320, 380, "Livello %u", level);
    }
    text_button(7, cx, 388, "OK");
}

/* ---------- Metronomo (impostazioni prima della sessione a tempo) ---------- */

#define METRO_BPM_Y   180
#define METRO_METER_Y 280
#define METRO_GO_Y    384

static int meter_index(void)
{
    for (int i = 0; i < COUNT(METERS); i++) {
        if (METERS[i] == st()->beats) {
            return i;
        }
    }
    return 2;
}

static void show_metronome_page(void)
{
    const bit_state_t *s = st();
    const int cx = LV_HOR_RES / 2;
    text_at(0, UI_FONT_TITLE, cx, 92, 320, "METRONOMO");
    arrow_at(0, false, 100, METRO_BPM_Y);
    text_at(1, UI_FONT_TITLE, cx, METRO_BPM_Y, 180, "%u", s->bpm);
    arrow_at(1, true, LV_HOR_RES - 100, METRO_BPM_Y);
    text_at(2, UI_FONT_TEXT, cx, METRO_BPM_Y + 36, 180, "BPM");
    arrow_at(2, false, 100, METRO_METER_Y);
    text_at(3, UI_FONT_TITLE, cx, METRO_METER_Y, 180, "%u/%u", s->beats, s->beats == 6 ? 8 : 4);
    arrow_at(3, true, LV_HOR_RES - 100, METRO_METER_Y);
    text_button(4, cx, METRO_GO_Y, "VIA");
}

static void metronome_tap(lv_point_t p)
{
    bit_state_t *s = st();
    const int step = p.x < LV_HOR_RES / 2 ? -1 : 1;
    if (p.y > METRO_BPM_Y - 50 && p.y < METRO_BPM_Y + 50) {
        const int bpm = s->bpm + step * BPM_STEP;
        s->bpm = bpm < BPM_MIN ? BPM_MIN : bpm > BPM_MAX ? BPM_MAX : bpm;
    } else if (p.y > METRO_METER_Y - 40 && p.y < METRO_METER_Y + 40) {
        s->beats = METERS[cycle(meter_index(), step, COUNT(METERS))];
    } else {
        return;
    }
    bit_audio_play(BIT_SOUND_CLICK);
    bit_game_changed();
    show_metronome_page();
}

/* ---------- Livelli ---------- */

static void level_number(int slot, int n, bool full, const round_point_t *c)
{
    char text[4];
    const int len = snprintf(text, sizeof(text), "%d", n > 99 ? 99 : n);
    const lv_image_dsc_t *const *set = full ? LEVEL_FULL : LEVEL_EMPTY;
    const int last_w = set[text[len - 1] - '0']->header.w;
    int x = c->x - ((len - 1) * LEVEL_DIGIT_ADVANCE + last_w) / 2;
    for (int i = 0; i < 2; i++) {
        lv_obj_t *d = s_level_digits[slot][i];
        if (i >= len) {
            lv_obj_add_flag(d, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        const lv_image_dsc_t *img = set[text[i] - '0'];
        lv_image_set_src(d, img);
        lv_obj_set_style_image_recolor(d, lv_color_hex(full ? 0x000000 : ORANGE), 0);
        lv_obj_set_pos(d, x, c->y - img->header.h / 2);
        lv_obj_remove_flag(d, LV_OBJ_FLAG_HIDDEN);
        x += LEVEL_DIGIT_ADVANCE;
    }
}

static void show_levels(void)
{
    const bit_state_t *s = st();
    const uint8_t level = bit_core_level(s->points_total);
    const int page = level == 0 ? 0 : (level - 1) / 3;  // pagina con le caselle 3*page+1 .. 3*page+3
    const int filled = level - 3 * page;
    const int layout = page % 2;
    set_img(s_base, &LEVEL_BASE[layout]);
    set_img(s_patch, &LEVEL_PATCH[layout * 4 + filled]);
    for (int i = 0; i < 3; i++) {
        level_number(i, 3 * page + i + 1, i < filled, &LEVEL_SLOTS[layout][i]);
    }
    const round_point_t *t = &LEVEL_TEXT[layout];
    if (level < BIT_LEVEL_MAX) {
        text_at(0, UI_FONT_TEXT, t->x, t->y, 190, "Livello %u\nmancano\n%lu punti", level,
                (unsigned long)(bit_core_level_points(level + 1) - s->points_total));
    } else {
        text_at(0, UI_FONT_TEXT, t->x, t->y, 190, "Livello %u\nmassimo!", level);
    }
}

/* ---------- Negozio ---------- */

static int s_shop_list[ITEM_COUNT];  // accessori non ancora comprati
static int s_shop_count;
static int s_shop_page;
static int s_selected_item;

static int shop_pages(void)
{
    return (s_shop_count + SHOP_ROW_COUNT - 1) / SHOP_ROW_COUNT;
}

static void shop_build(void)
{
    s_shop_count = 0;
    for (int i = 0; i < bit_view_item_count(); i++) {
        if (!(st()->owned_items & (1u << i))) {
            s_shop_list[s_shop_count++] = i;
        }
    }
    if (s_shop_page >= shop_pages()) {
        s_shop_page = shop_pages() ? shop_pages() - 1 : 0;
    }
}

static bool item_locked(const bit_item_info_t *it)
{
    return bit_core_level(st()->points_total) < it->level;
}

static void show_shop(void)
{
    shop_build();
    set_img(s_base, &(placed_t){IMG(negozio, NEGOZIO)});
    hud_show(&HUD_SHOP, st()->points);
    for (int k = 0; k < SHOP_ROW_COUNT; k++) {
        const int n = s_shop_page * SHOP_ROW_COUNT + k;
        lv_obj_t *img = s_items[k];
        if (n >= s_shop_count) {
            lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        const bit_item_info_t it = bit_view_item(s_shop_list[n]);
        lv_image_set_src(img, it.shop);
        lv_obj_set_pos(img, SHOP_SLOTS[k].x - it.shop->header.w / 2, SHOP_SLOTS[k].y - it.shop->header.h / 2);
        // Grigio: bloccato dal livello o troppo caro
        const bool grey = item_locked(&it) || st()->points < it.price;
        lv_obj_set_style_image_recolor(img, lv_color_hex(GREY_ITEM), 0);
        lv_obj_set_style_image_recolor_opa(img, grey ? LV_OPA_80 : LV_OPA_TRANSP, 0);
        lv_obj_remove_flag(img, LV_OBJ_FLAG_HIDDEN);
    }
    if (!s_shop_count) {
        text_at(0, UI_FONT_TEXT, LV_HOR_RES / 2, 410, 260, "Hai già tutto!");
    } else if (shop_pages() > 1) {
        text_at(0, UI_FONT_TEXT, LV_HOR_RES / 2, 428, 120, "%d/%d", s_shop_page + 1, shop_pages());
    }
}

static void buy_selected(void)
{
    const bit_item_info_t it = bit_view_item(s_selected_item);
    if (!bit_core_spend(st(), it.price)) {
        return;
    }
    st()->owned_items |= 1u << s_selected_item;
    bit_game_save_now();
    bit_audio_play(BIT_SOUND_BUY);
    ESP_LOGI(TAG, "comprato: %s", it.name);
    dialog(S_NEGOZIO, false, NULL, "Fatto! Lo trovi nei Cosmetici");
}

static void shop_select(int row)
{
    const int n = s_shop_page * SHOP_ROW_COUNT + row;
    if (n >= s_shop_count) {
        return;
    }
    s_selected_item = s_shop_list[n];
    const bit_item_info_t it = bit_view_item(s_selected_item);
    if (item_locked(&it)) {
        bit_audio_play(BIT_SOUND_ERROR);
        dialog(S_NEGOZIO, false, NULL, "Verrà sbloccato al livello %u", it.level);
    } else if (st()->points < it.price) {
        bit_audio_play(BIT_SOUND_ERROR);
        dialog(S_NEGOZIO, false, NULL, "Ti servono %u punti (ne hai %lu)", it.price, (unsigned long)st()->points);
    } else {
        dialog(S_NEGOZIO, true, buy_selected, "Vuoi acquistare questo elemento?\nCosta %u punti", it.price);
    }
}

/* ---------- Luce e Suono ---------- */

static uint8_t *setting_value(void)
{
    return s_state == S_LUCE ? &st()->light : &st()->volume;
}

static int slider_y(void)
{
    return s_state == S_LUCE ? SLIDER_LUCE_Y : SLIDER_SUONO_Y;
}

// Icona del terzo in cui sta il valore; slider: barra vuota, parte piena fino al cursore, cursore
static void show_setting(void)
{
    const int v = *setting_value();
    const int third = v < 34 ? 0 : v < 67 ? 1 : 2;
    set_img(s_base, s_state == S_LUCE ? &LIGHT_ICON[third] : &SOUND_ICON[third]);
    const int y = slider_y();
    const int knob = (SLIDER_KNOB_MIN + v * (SLIDER_KNOB_MAX - SLIDER_KNOB_MIN) / 100) & ~1;
    set_img(s_slider_empty, &(placed_t){&img_slider_vuoto, SLIDER_EMPTY_POS.x, y});
    lv_obj_set_pos(s_slider_clip, SLIDER_FULL_POS.x, y);
    lv_obj_set_size(s_slider_clip, knob - SLIDER_FULL_POS.x + img_slider_cursore.header.w / 2,
                    img_slider_pieno.header.h);
    lv_obj_remove_flag(s_slider_clip, LV_OBJ_FLAG_HIDDEN);
    set_img(s_slider_knob, &(placed_t){&img_slider_cursore, knob, SLIDER_KNOB_POS.y - SLIDER_LUCE_Y + y});
}

static bool on_slider(lv_point_t p)
{
    const int y = slider_y();
    return p.y > y - 40 && p.y < y + 90;
}

static void slider_drag(lv_point_t p)
{
    const int x = p.x - img_slider_cursore.header.w / 2;
    int v = (x - SLIDER_KNOB_MIN) * 100 / (SLIDER_KNOB_MAX - SLIDER_KNOB_MIN);
    v = v < 0 ? 0 : v > 100 ? 100 : v;
    uint8_t *value = setting_value();
    if (*value == v) {
        return;
    }
    *value = (uint8_t)v;
    if (s_state == S_LUCE) {
        bsp_backlight_set(5 + v * 95 / 100);
    } else {
        bit_audio_set_volume(v);
    }
    bit_game_changed();
    show_setting();
}

/* ---------- Schermate ---------- */

static bool keeps_screen_on(state_t s)
{
    return s == S_LIBERO || s == S_TEMPO || s == S_ACCORDA;
}

static void show(state_t state)
{
    const state_t old = s_state;
    s_state = state;
    s_pressed = NULL;
    s_dragging = false;
    lv_anim_delete(s_base, NULL);
    lv_anim_delete(s_base_next, NULL);
    lv_obj_add_flag(s_base_next, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_icon, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_icon_next, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(s_icon_timer);
    if (s_boot_timer) {
        lv_timer_delete(s_boot_timer);
        s_boot_timer = NULL;
    }
    lv_timer_pause(s_audio_timer);
    if (old == S_LIBERO || old == S_TEMPO) {
        lv_timer_pause(s_minute_timer);
        lv_timer_pause(s_metro_timer);
    }
    bit_view_hide();
    hud_hide();
    bit_audio_listen(state == S_ACCORDA || state == S_LIBERO || state == S_TEMPO);
    lv_obj_set_style_opa(s_base, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_base, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_cover[0], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_cover[1], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_button, LV_OBJ_FLAG_HIDDEN);
    wave_hide();
    lv_anim_delete(s_opt, NULL);
    lv_obj_add_flag(s_opt, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_cosm_pressed, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_batt, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(s_batt_timer);
    s_tbtn.on = false;
    for (int i = 0; i < ARROW_COSMETICI_COUNT; i++) {
        lv_obj_add_flag(s_arrows[i], LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_add_flag(s_slider_empty, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_slider_clip, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_slider_knob, LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < LABEL_COUNT; i++) {
        lv_obj_add_flag(s_labels[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (int i = 0; i < SHOP_ROW_COUNT; i++) {
        lv_obj_add_flag(s_items[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (int i = 0; i < 3; i++) {
        lv_obj_add_flag(s_level_digits[i][0], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_level_digits[i][1], LV_OBJ_FLAG_HIDDEN);
    }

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
            show_arrows(ARROWS, ARROW_COUNT);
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
        case S_METRONOME:
            show_metronome_page();
            break;
        case S_LIBERO:
        case S_TEMPO:
            if (state == S_LIBERO) {
                set_img(s_base, &(placed_t){IMG(sessione_libero, SESSIONE_LIBERO)});
                wave_show(&WAVE_FREE);
                bit_place(&SPOT_LIBERO);
            } else {
                set_img(s_base, &(placed_t){IMG(sessione_tempo_0, SESSIONE_TEMPO_0)});
                wave_show(&WAVE_BEAT);
                bit_place(&SPOT_TEMPO);
                lv_timer_set_period(s_metro_timer, 60000 / st()->bpm);
                lv_timer_reset(s_metro_timer);
                lv_timer_resume(s_metro_timer);
            }
            session_start(state == S_TEMPO);
            session_hud();
            lv_timer_resume(s_audio_timer);
            break;
        case S_SUMMARY:
            show_summary();
            break;
        case S_ACCORDA:
            set_img(s_base, &(placed_t){IMG(accorda_rosso, ACCORDA_ROSSO)});
            set_img(s_patch, &TUNER_YELLOW);
            bit_place(&SPOT_ACCORDA);
            bit_view_set_expression(BIT_EXPR_SAD);
            text_at(0, UI_FONT_TEXT, SPOT_ACCORDA.x + 85, 104, 200, "LA %u Hz", st()->ref_hz);
            lv_timer_resume(s_audio_timer);
            break;
        case S_LIVELLI:
            show_levels();
            break;
        case S_NEGOZIO:
            show_shop();
            break;
        case S_COSMETICI:
            set_img(s_base, &(placed_t){IMG(cosmetici, COSMETICI)});
            show_arrows(ARROWS_COSM, ARROW_COSMETICI_COUNT);
            bit_place(&SPOT_COSMETICI);
            break;
        case S_OPZIONI:
            // Tendina ferma in posizione (la discesa e la risalita le fa curtain())
            lv_obj_set_y(s_opt, 0);
            lv_obj_remove_flag(s_opt, LV_OBJ_FLAG_HIDDEN);
            battery_show();
            break;
        case S_LUCE:
        case S_SUONO:
            show_setting();
            break;
        case S_DIALOG:
            set_img(s_base, &(placed_t){IMG(acquisto, ACQUISTO)});
            if (!s_dlg.question) {
                cover(0, &DLG_BUTTONS);  // solo un messaggio: si chiude toccando
            }
            text_at(0, UI_FONT_TEXT, DLG_TEXT.x + DLG_TEXT.w / 2, DLG_TEXT.y + DLG_TEXT.h / 2 + 4, 236, "%s",
                    s_dlg.text);
            break;
    }
}

static void curtain_opened(lv_anim_t *a)
{
    show(S_OPZIONI);
}

static void curtain_closed(lv_anim_t *a)
{
    lv_obj_add_flag(s_opt, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_batt, LV_OBJ_FLAG_HIDDEN);
}

// La tendina delle impostazioni scende sopra la schermata attuale o risale scoprendo quella sotto.
// Si muove un solo oggetto (righe e batteria insieme); finché si muove i tocchi non contano.
static void curtain(bool down)
{
    if (s_pressed) {
        lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
        s_pressed = NULL;
    }
    battery_update(NULL);
    lv_obj_remove_flag(s_batt, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_opt, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_opt);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_opt);
    lv_anim_set_exec_cb(&a, drop_cb);
    lv_anim_set_values(&a, down ? -LV_VER_RES : 0, down ? 0 : -LV_VER_RES);
    lv_anim_set_duration(&a, DROP_MS);
    // Scende frenando e risale accelerando, come una tendina vera
    lv_anim_set_path_cb(&a, down ? lv_anim_path_ease_out : lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, down ? curtain_opened : curtain_closed);
    lv_anim_start(&a);
}

static void open_settings(void)
{
    if (s_state == S_LIBERO || s_state == S_TEMPO) {
        session_end();  // la sessione si chiude: alla fine si vede il riepilogo
        s_settings_return = S_SUMMARY;
    } else {
        s_settings_return = s_state;
    }
    curtain(true);
}

static void close_settings(void)
{
    show(s_settings_return);
    curtain(false);
}

static void back(void)
{
    switch (s_state) {
        case S_LIBERO:
        case S_TEMPO:
            session_end();
            show(S_SUMMARY);
            break;
        case S_SUMMARY:
        case S_METRONOME:
            show(S_PRATICA);
            break;
        case S_PRATICA:
        case S_ACCORDA:
        case S_NEGOZIO:
        case S_LIVELLI:
            show(S_MENU);  // s_menu è ancora la voce da cui si era entrati
            break;
        case S_OPZIONI:
            close_settings();
            break;
        case S_LUCE:
        case S_SUONO:
        case S_COSMETICI:
            show(S_OPZIONI);
            break;
        case S_DIALOG:
            show(s_dlg.back);
            break;
        case S_CONFIRM:
            show(S_COLOR);
            break;
        default:
            break;
    }
}

/* ---------- Azioni ---------- */

static void revive(void)
{
    bit_core_revive(st());
    bit_game_save_now();
    bit_audio_play(BIT_SOUND_REVIVE);
    ESP_LOGI(TAG, "il Bit è tornato in vita: livello %u", bit_core_level(st()->points_total));
    bit_view_refresh();
    bit_view_hop();
}

static void ask_revive(state_t back_to)
{
    dialog(back_to, true, revive, "Riportare BIT in vita? Perdi i punti e metà dei livelli");
}

static void shutdown(void)
{
    ESP_LOGI(TAG, "spegnimento: si salva tutto e il tempo continua a contare");
    bit_game_prepare_shutdown();
    bit_audio_stop();
    bsp_deep_sleep();
}

static void reset_bit(void)
{
    bit_game_reset();
    apply_settings();
    round_ui_restart();
}

static void screen_power(bool on)
{
    if (on == !s_screen_off) {
        return;
    }
    s_screen_off = !on;
    bsp_display_power(on);
    if (on) {
        lv_display_trigger_activity(NULL);
        apply_settings();
    }
    ESP_LOGI(TAG, "schermo %s", on ? "acceso" : "spento");
}

static void idle_cb(lv_timer_t *t)
{
    if (!s_screen_off && !keeps_screen_on(s_state) && lv_display_get_inactive_time(NULL) > SCREEN_OFF_MS) {
        screen_power(false);
    }
}

/* ---------- Scelta dell'aspetto e cosmetici ---------- */

static void blink_end_cb(lv_timer_t *t)
{
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
}

// Prossimo accessorio comprato (o nessuno) nella direzione step; false se non ce ne sono
static bool next_item(int step)
{
    bit_state_t *s = st();
    const int count = bit_view_item_count();
    if (!(s->owned_items & ((1u << count) - 1))) {
        return false;
    }
    // Giro: nessuno, poi gli accessori comprati in ordine
    int pos = s->item < count ? s->item + 1 : 0;
    do {
        pos = cycle(pos, step, count + 1);
    } while (pos && !((s->owned_items >> (pos - 1)) & 1));
    s->item = pos ? pos - 1 : BIT_NO_ITEM;
    return true;
}

static void arrow_touched(const round_rect_t *arrows, int i)
{
    bit_state_t *s = st();
    const int step = (i % 2) ? 1 : -1;
    if (i / 2 == ROW_ITEM && !next_item(step)) {
        bit_audio_play(BIT_SOUND_ERROR);
        dialog(S_COSMETICI, false, NULL, "Nessun accessorio: comprali nel Negozio");
        return;
    }
    const round_rect_t *r = &arrows[i];
    lv_obj_set_pos(s_blink, r->x, r->y);
    lv_obj_set_size(s_blink, r->w, r->h);
    lv_obj_remove_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_blink);
    lv_timer_t *t = lv_timer_create(blink_end_cb, 120, NULL);
    lv_timer_set_repeat_count(t, 1);

    switch (i / 2) {
        case ROW_UI_COLOR:
            s->ui_color = cycle(s->ui_color, step, COUNT(BIT_COLORS));
            apply_settings();
            break;
        case ROW_EYES:
            s->eyes = cycle(s->eyes, step, EYES_COUNT);
            break;
        case ROW_MOUTH:
            s->mouth = cycle(s->mouth, step, MOUTH_COUNT);
            break;
        case ROW_COLOR:
            s->color = cycle(s->color, step, COUNT(BIT_COLORS));
            break;
        default:
            break;  // accessorio: già cambiato
    }
    bit_audio_play(BIT_SOUND_CLICK);
    bit_game_changed();
    bit_view_refresh();
    bit_view_hop();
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
        case S_COSMETICI:
            list[n++] = &COSM_OK;
            break;
        case S_CONFIRM:
            list[n++] = &CONFIRM_NO;
            list[n++] = &CONFIRM_SI;
            break;
        case S_DIALOG:
            if (s_dlg.question) {
                list[n++] = &DLG_NO;
                list[n++] = &DLG_SI;
            }
            break;
        case S_PRATICA:
            list[n++] = &PRATICA_LIBERO;
            list[n++] = &PRATICA_TEMPO;
            break;
        case S_OPZIONI:
            if (!lv_anim_get(s_opt, NULL)) {
                for (int i = 0; i < OPT_COUNT; i++) {
                    list[n++] = &OPT_BTN[i];
                }
            }
            break;
        case S_MENU:
            if (MENU_BTN[s_menu].pressed.img && !lv_anim_get(s_base_next, NULL)) {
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
        case OPT_LUCE:
            show(S_LUCE);
            break;
        case OPT_SUONO:
            show(S_SUONO);
            break;
        case OPT_COSMETICI:
            show(S_COSMETICI);
            break;
        case OPT_ARRESTO:
            dialog(S_OPZIONI, true, shutdown, "Vuoi spegnere BIT?");
            break;
        case OPT_RESET:
            dialog(S_OPZIONI, true, reset_bit, "Vuoi cancellare BIT? Si ricomincia da capo");
            break;
    }
}

static void enter_menu_item(int item)
{
    switch (item) {
        case M_PRATICA:
            if (is_dead()) {
                ask_revive(S_MENU);
            } else {
                show(S_PRATICA);
            }
            break;
        case M_ACCORDA:
            show(S_ACCORDA);
            break;
        case M_LIVELLI:
            show(S_LIVELLI);
            break;
        case M_NEGOZIO:
            s_shop_page = 0;
            show(S_NEGOZIO);
            break;
        default:
            break;
    }
}

static void button_activated(const button_t *b)
{
    bit_audio_play(BIT_SOUND_CLICK);
    if (b >= INFO_BTN && b < INFO_BTN + 3) {
        show(s_state == S_INFO_3 ? S_COLOR : s_state + 1);
    } else if (b == &COLOR_OK) {
        show(S_CONFIRM);
    } else if (b == &COSM_OK) {
        bit_game_save_now();
        show(S_OPZIONI);
    } else if (b == &CONFIRM_NO) {
        show(S_COLOR);
    } else if (b == &CONFIRM_SI) {
        st()->onboarded = 1;
        bit_game_save_now();
        s_menu = M_HOME;
        show(S_MENU);
    } else if (b == &DLG_NO) {
        show(s_dlg.back);
    } else if (b == &DLG_SI) {
        const dialog_cb_t cb = s_dlg.on_yes;
        show(s_dlg.back);
        if (cb) {
            cb();
        }
    } else if (b == &PRATICA_LIBERO) {
        show(S_LIBERO);
    } else if (b == &PRATICA_TEMPO) {
        show(S_METRONOME);
    } else if (b >= OPT_BTN && b < OPT_BTN + OPT_COUNT) {
        option_selected(b - OPT_BTN);
    } else if (b >= MENU_BTN && b < MENU_BTN + MENU_COUNT) {
        enter_menu_item(b - MENU_BTN);
    }
}

static void tap(lv_point_t p)
{
    switch (s_state) {
        case S_COLOR:
        case S_COSMETICI: {
            const round_rect_t *arrows = (s_state == S_COLOR) ? ARROWS : ARROWS_COSM;
            const int count = (s_state == S_COLOR) ? ARROW_COUNT : ARROW_COSMETICI_COUNT;
            for (int i = 0; i < count; i++) {
                // Zona di tocco un po' più larga della freccia disegnata
                const round_rect_t r = {arrows[i].x - 12, arrows[i].y - 6, arrows[i].w + 24, arrows[i].h + 12};
                if (inside(&r, p)) {
                    arrow_touched(arrows, i);
                    return;
                }
            }
            break;
        }
        case S_MENU:
            if (s_menu == M_HOME && bit_view_hit(p)) {
                if (is_dead()) {
                    ask_revive(S_MENU);
                } else {
                    // Toccato, il Bit saltella e fa un suono
                    bit_view_hop();
                    bit_audio_play(BIT_SOUND_TAP);
                }
            }
            break;
        case S_NEGOZIO:
            for (int i = 0; i < SHOP_ROW_COUNT; i++) {
                if (inside(&SHOP_ROWS[i], p)) {
                    shop_select(i);
                    return;
                }
            }
            break;
        case S_METRONOME:
            metronome_tap(p);
            break;
        case S_ACCORDA:
            if (p.y < SPOT_ACCORDA.y && p.x < 300) {
                // La del riferimento: 440 -> 432 -> 430 Hz
                int i = 0;
                while (i < COUNT(REFERENCES) && REFERENCES[i] != st()->ref_hz) {
                    i++;
                }
                st()->ref_hz = REFERENCES[(i + 1) % COUNT(REFERENCES)];
                bit_audio_set_reference(st()->ref_hz);
                bit_game_changed();
                bit_audio_play(BIT_SOUND_CLICK);
                text_at(0, UI_FONT_TEXT, SPOT_ACCORDA.x + 85, 104, 200, "LA %u Hz", st()->ref_hz);
            }
            break;
        case S_DIALOG:
            if (!s_dlg.question) {
                show(s_dlg.back);
            }
            break;
        default:
            break;
    }
}

static void screen_cb(lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_active();
    lv_point_t p;
    if (s_screen_off) {
        return;  // schermo spento: si riaccende solo con PWR
    }
    if (lv_anim_get(s_opt, NULL)) {
        s_gesture = true;  // la tendina si sta muovendo: questo tocco non conta, nemmeno quando si alza il dito
        return;
    }
    switch (lv_event_get_code(e)) {
        case LV_EVENT_PRESSED:
            s_gesture = false;
            lv_indev_get_point(indev, &p);
            s_press_pt = p;
            s_dragging = (s_state == S_LUCE || s_state == S_SUONO) && on_slider(p);
            if (s_dragging) {
                slider_drag(p);
                break;
            }
            if (s_tbtn.on && inside(&s_tbtn.rect, p)) {
                text_button_press(true);
                break;
            }
            s_pressed = button_at(p);
            if (s_pressed) {
                set_img(s_patch, &s_pressed->pressed);
                lv_obj_move_foreground(s_patch);
                if (s_pressed == &OPT_BTN[OPT_COSMETICI]) {
                    lv_obj_remove_flag(s_cosm_pressed, LV_OBJ_FLAG_HIDDEN);
                    lv_obj_move_foreground(s_cosm_pressed);
                }
            }
            break;
        case LV_EVENT_PRESSING:
            if (s_dragging) {
                lv_indev_get_point(indev, &p);
                slider_drag(p);
            }
            break;
        case LV_EVENT_GESTURE: {
            if (s_dragging) {
                break;
            }
            s_gesture = true;
            if (s_tbtn.pressed) {
                text_button_press(false);
            }
            if (s_pressed) {
                lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
                lv_obj_add_flag(s_cosm_pressed, LV_OBJ_FLAG_HIDDEN);
                s_pressed = NULL;
            }
            const lv_dir_t dir = lv_indev_get_gesture_dir(indev);
            const bool in_settings = s_state == S_OPZIONI || s_state == S_LUCE || s_state == S_SUONO || s_state == S_COSMETICI;
            if (dir == LV_DIR_BOTTOM && s_press_pt.y < TOP_EDGE_PX && s_state >= S_MENU && !in_settings &&
                s_state != S_DIALOG) {
                open_settings();  // tendina dall'alto, da qualsiasi schermata
            } else if (s_state == S_MENU && (dir == LV_DIR_LEFT || dir == LV_DIR_RIGHT)) {
                slide_menu(dir == LV_DIR_LEFT ? 1 : -1);
            } else if (s_state == S_NEGOZIO && (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM)) {
                if (shop_pages() > 1) {
                    s_shop_page = cycle(s_shop_page, dir == LV_DIR_TOP ? 1 : -1, shop_pages());
                    show(S_NEGOZIO);
                }
            } else if (s_state == S_OPZIONI && dir == LV_DIR_TOP) {
                close_settings();
            } else if (dir == LV_DIR_RIGHT) {
                back();
            }
            lv_indev_wait_release(indev);
            break;
        }
        case LV_EVENT_RELEASED: {
            if (s_dragging) {
                s_dragging = false;
                if (s_state == S_SUONO) {
                    bit_audio_play(BIT_SOUND_TAP);  // prova del volume
                }
                break;
            }
            if (s_gesture) {
                break;
            }
            lv_indev_get_point(indev, &p);
            if (s_tbtn.pressed) {
                text_button_press(false);
                if (inside(&s_tbtn.rect, p)) {
                    bit_audio_play(BIT_SOUND_CLICK);
                    show(s_state == S_METRONOME ? S_TEMPO : S_PRATICA);  // VIA, oppure OK del riepilogo
                }
                break;
            }
            const button_t *b = s_pressed;
            s_pressed = NULL;
            if (b) {
                lv_obj_add_flag(s_patch, LV_OBJ_FLAG_HIDDEN);
                lv_obj_add_flag(s_cosm_pressed, LV_OBJ_FLAG_HIDDEN);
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
    if (button == BSP_BUTTON_PWR) {
        if (event == BSP_BUTTON_LONG_PRESS) {
            shutdown();  // tenuto premuto 5 s: si spegne salvando tutto
        } else if (event == BSP_BUTTON_CLICK) {
            screen_power(s_screen_off);  // come uno smartphone: spegne o riaccende lo schermo
        }
        return;
    }
#if CONFIG_BIT_DEMO_TIME
    // BOOT non serve all'utente; in modalità demo un doppio clic fa passare un giorno
    if (button == BSP_BUTTON_BOOT && event == BSP_BUTTON_DOUBLE_CLICK) {
        bit_game_skip_day();
        bit_view_refresh();
    }
#endif
}

void round_ui_restart(void)
{
    lv_screen_load(s_scr);
    s_menu = M_HOME;
    show(S_BOOT);
}

static lv_obj_t *new_image(void)
{
    lv_obj_t *img = lv_image_create(s_scr);
    lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
    return img;
}

// Valori salvati fuori scala (o da un firmware con meno colori, occhi o bocche): si torna a valori validi
static void sanitize(bit_state_t *s)
{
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
    if (s->item >= ITEM_COUNT || !((s->owned_items >> s->item) & 1)) {
        s->item = BIT_NO_ITEM;
    }
    if (s->light > 100) {
        s->light = 100;
    }
    if (s->volume > 100) {
        s->volume = 60;
    }
    if (s->bpm < BPM_MIN || s->bpm > BPM_MAX) {
        s->bpm = 80;
    }
    if (s->beats != 2 && s->beats != 3 && s->beats != 4 && s->beats != 6) {
        s->beats = 4;
    }
    if (s->ref_hz != 440 && s->ref_hz != 432 && s->ref_hz != 430) {
        s->ref_hz = 440;
    }
}

void round_ui_create(void)
{
    COLOR_OK = COSM_OK;
    COLOR_OK.rect.x += OK_SHIFT.x;
    COLOR_OK.rect.y += OK_SHIFT.y;
    COLOR_OK.pressed.x += OK_SHIFT.x;
    COLOR_OK.pressed.y += OK_SHIFT.y;
    bit_game_init(DEFAULT_EYES, DEFAULT_MOUTH);
    sanitize(st());

    s_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_scr, lv_color_black(), 0);
    lv_obj_remove_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(s_scr, screen_cb, LV_EVENT_GESTURE, NULL);

    // Dal basso verso l'alto: sfondo, toppe, numeri, slider, Bit, testi
    s_base = new_image();
    s_base_next = new_image();
    s_icon = new_image();
    s_icon_next = new_image();
    s_icon_timer = lv_timer_create(icon_timer_cb, ICON_BOB_MS, NULL);
    lv_timer_pause(s_icon_timer);
    s_patch = new_image();
    for (int i = 0; i < HUD_MAX_DIGITS; i++) {
        s_digits[i] = new_image();
        lv_obj_set_style_image_recolor(s_digits[i], lv_color_hex(DIGIT_COLOR), 0);
        lv_obj_set_style_image_recolor_opa(s_digits[i], LV_OPA_COVER, 0);
    }
    for (int i = 0; i < SHOP_ROW_COUNT; i++) {
        s_items[i] = new_image();
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            s_level_digits[i][j] = new_image();
            lv_obj_set_style_image_recolor_opa(s_level_digits[i][j], LV_OPA_COVER, 0);
        }
    }
    s_wave_clip = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_wave_clip);
    lv_obj_remove_flag(s_wave_clip, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_wave_clip, LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < 3; i++) {
        s_wave_tiles[i] = lv_image_create(s_wave_clip);
        lv_obj_remove_flag(s_wave_tiles[i], LV_OBJ_FLAG_CLICKABLE);
    }
    s_wave_ends[0] = new_image();
    s_wave_ends[1] = new_image();
    s_wave_timer = lv_timer_create(wave_timer_cb, WAVE_MS, NULL);
    lv_timer_pause(s_wave_timer);

    // Tendina delle impostazioni: una riga ritagliata dalla tavola per ogni pulsante, più la batteria
    s_opt = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_opt);
    lv_obj_set_style_bg_color(s_opt, lv_color_black(), 0);  // tendina piena: sotto non si vede niente
    lv_obj_set_style_bg_opa(s_opt, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_opt, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(s_opt, LV_HOR_RES, LV_VER_RES);
    lv_obj_add_flag(s_opt, LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < OPT_COUNT; i++) {
        const button_t *src = &OPT_SRC[i];
        const int y = OPT_TOP + i * OPT_STEP;
        OPT_BTN[i] = *src;
        OPT_BTN[i].rect.y = y;
        OPT_BTN[i].pressed.y = src->pressed.y - src->rect.y + y;
        lv_obj_t *row = lv_obj_create(s_opt);  // i figli fuori dalla riga non si vedono
        lv_obj_remove_style_all(row);
        lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(row, src->rect.x, y);
        lv_obj_set_size(row, src->rect.w, src->rect.h);
        lv_obj_t *img = lv_image_create(row);
        lv_image_set_src(img, OPT_BASE.img);
        lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_pos(img, OPT_BASE.x - src->rect.x, OPT_BASE.y - src->rect.y);
        if (i == OPT_COSMETICI) {
            // Cornice di Luce, la scritta la mette il firmware
            lv_obj_t *blank = lv_obj_create(row);
            lv_obj_remove_style_all(blank);
            lv_obj_set_style_bg_color(blank, lv_color_black(), 0);
            lv_obj_set_style_bg_opa(blank, LV_OPA_COVER, 0);
            lv_obj_remove_flag(blank, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_pos(blank, OPT_TEXT_INSET, OPT_TEXT_INSET);
            lv_obj_set_size(blank, src->rect.w - 2 * OPT_TEXT_INSET, src->rect.h - 2 * OPT_TEXT_INSET);
            lv_obj_t *l = ui_label(row, UI_FONT_BUTTON);
            lv_label_set_text(l, "COSMETICI");
            lv_obj_center(l);
        }
    }

    // Batteria: contorno con il polo a destra, riempimento a quadretti, percentuale in Pixel Operator
    s_batt = lv_obj_create(s_opt);
    lv_obj_remove_style_all(s_batt);
    lv_obj_remove_flag(s_batt, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(s_batt, 200, BATT_H);
    lv_obj_set_pos(s_batt, (LV_HOR_RES - 200) / 2, BATT_Y);
    lv_obj_add_flag(s_batt, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *body = lv_obj_create(s_batt);
    lv_obj_remove_style_all(body);
    lv_obj_set_style_border_color(body, lv_color_hex(ORANGE), 0);
    lv_obj_set_style_border_width(body, BATT_LINE, 0);
    lv_obj_set_style_border_opa(body, LV_OPA_COVER, 0);
    lv_obj_set_size(body, BATT_W, BATT_H);
    lv_obj_set_pos(body, 20, 0);
    lv_obj_t *cap = lv_obj_create(s_batt);
    lv_obj_remove_style_all(cap);
    lv_obj_set_style_bg_color(cap, lv_color_hex(ORANGE), 0);
    lv_obj_set_style_bg_opa(cap, LV_OPA_COVER, 0);
    lv_obj_set_size(cap, BATT_LINE, BATT_H / 2);
    lv_obj_set_pos(cap, 20 + BATT_W, BATT_H / 4);
    s_batt_fill = lv_obj_create(s_batt);
    lv_obj_remove_style_all(s_batt_fill);
    lv_obj_set_style_bg_color(s_batt_fill, lv_color_hex(ORANGE), 0);
    lv_obj_set_style_bg_opa(s_batt_fill, LV_OPA_COVER, 0);
    lv_obj_set_pos(s_batt_fill, 20 + 2 * BATT_LINE, 2 * BATT_LINE);
    lv_obj_set_size(s_batt_fill, 0, BATT_H - 4 * BATT_LINE);
    s_batt_label = ui_label(s_batt, UI_FONT_TEXT);
    lv_obj_set_width(s_batt_label, 90);
    lv_obj_set_style_text_align(s_batt_label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_align(s_batt_label, LV_ALIGN_LEFT_MID, 20 + BATT_W + BATT_LINE + 12, 0);
    s_batt_timer = lv_timer_create(battery_update, 5000, NULL);
    lv_timer_pause(s_batt_timer);

    s_slider_empty = new_image();
    s_slider_clip = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_slider_clip);
    lv_obj_remove_flag(s_slider_clip, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_slider_clip, LV_OBJ_FLAG_HIDDEN);
    s_slider_full = lv_image_create(s_slider_clip);
    lv_image_set_src(s_slider_full, &img_slider_pieno);
    lv_obj_remove_flag(s_slider_full, LV_OBJ_FLAG_CLICKABLE);
    s_slider_knob = new_image();
    s_button = new_image();
    for (int i = 0; i < ARROW_COSMETICI_COUNT; i++) {
        s_arrows[i] = new_image();
    }
    bit_view_create(s_scr);
    for (int i = 0; i < LABEL_COUNT; i++) {
        s_labels[i] = ui_label(s_scr, UI_FONT_TEXT);
        lv_label_set_long_mode(s_labels[i], LV_LABEL_LONG_WRAP);
        lv_obj_add_flag(s_labels[i], LV_OBJ_FLAG_HIDDEN);
    }
    s_blink = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_blink);
    lv_obj_set_style_bg_color(s_blink, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_blink, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_blink, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(s_blink, LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < 2; i++) {
        s_cover[i] = lv_obj_create(s_scr);
        lv_obj_remove_style_all(s_cover[i]);
        lv_obj_set_style_bg_color(s_cover[i], lv_color_black(), 0);
        lv_obj_set_style_bg_opa(s_cover[i], LV_OPA_COVER, 0);
        lv_obj_remove_flag(s_cover[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(s_cover[i], LV_OBJ_FLAG_HIDDEN);
    }

    // Cosmetici premuto: sopra la toppa di Luce premuto, pieno arancione con la scritta nera
    const round_rect_t *cr = &OPT_BTN[OPT_COSMETICI].rect;
    s_cosm_pressed = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_cosm_pressed);
    lv_obj_set_style_bg_color(s_cosm_pressed, lv_color_hex(ORANGE), 0);
    lv_obj_set_style_bg_opa(s_cosm_pressed, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_cosm_pressed, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(s_cosm_pressed, cr->x + OPT_TEXT_INSET, cr->y + OPT_TEXT_INSET);
    lv_obj_set_size(s_cosm_pressed, cr->w - 2 * OPT_TEXT_INSET, cr->h - 2 * OPT_TEXT_INSET);
    lv_obj_add_flag(s_cosm_pressed, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *cl = ui_label(s_cosm_pressed, UI_FONT_BUTTON);
    lv_label_set_text(cl, "COSMETICI");
    lv_obj_set_style_text_color(cl, lv_color_black(), 0);
    lv_obj_center(cl);

    s_audio_timer = lv_timer_create(audio_timer_cb, AUDIO_MS, NULL);
    lv_timer_pause(s_audio_timer);
    s_minute_timer = lv_timer_create(minute_cb, 60000, NULL);
    lv_timer_pause(s_minute_timer);
    s_metro_timer = lv_timer_create(metro_cb, 750, NULL);
    lv_timer_pause(s_metro_timer);
    lv_timer_create(idle_cb, 1000, NULL);
    apply_settings();
    round_ui_restart();
}
