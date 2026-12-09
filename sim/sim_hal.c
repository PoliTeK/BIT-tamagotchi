// Simulatore di BIT: l'interfaccia vera del firmware (main/round_ui.c e compagni) compilata in WebAssembly.
// Questo file prende il posto dell'hardware e implementa le stesse funzioni dei componenti del device:
// - bsp.h: display 466x466 (in un buffer RGBA che la pagina copia su un <canvas>), touch, luminosità,
//   batteria, spegnimento;
// - bit_audio.h: analisi del suono con lo stesso codice del device (components/pitch) sui campioni che
//   manda la pagina (microfono o corda simulata), e melodie a onda quadra suonate dal browser;
// - bit_store.h: stato salvato nel localStorage del browser e orologio virtuale.
// La pagina (sim/web) chiama le funzioni sim_* esportate qui sotto e fornisce in Module.bitHost
// salvataggio e suoni (vedi sim/web/sim.js).

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <emscripten.h>

#include "lvgl.h"

#include "bit_audio.h"
#include "bit_store.h"
#include "bsp.h"
#include "pitch.h"
#include "round_ui.h"

#define HRES 466
#define VRES 466
#define DRAW_LINES 40

#define SAMPLE_RATE 16000
#define BLOCK       1024
#define SILENCE_RMS 250
#define MEDIAN_LEN  3
#define ECHO_MS     80

#define SIM_API EMSCRIPTEN_KEEPALIVE

/* ---------- Ponte verso la pagina (Module.bitHost, facoltativo) ---------- */

EM_JS(void, host_save, (const uint8_t *data, int len), {
    const h = Module.bitHost;
    if (h && h.save) h.save(HEAPU8.slice(data, data + len));
});

// Copia in buf lo stato salvato e ne restituisce la lunghezza, -1 se non c'è
EM_JS(int, host_load, (uint8_t *buf, int max), {
    const h = Module.bitHost;
    const d = h && h.load ? h.load() : null;
    if (!d || d.length > max) return -1;
    HEAPU8.set(d, buf);
    return d.length;
});

EM_JS(void, host_erase, (void), {
    const h = Module.bitHost;
    if (h && h.erase) h.erase();
});

// Spegnimento simulato: ora virtuale e ora vera di quel momento, per contare il tempo passato da spento
EM_JS(void, host_save_sleep, (double clock_s, double wall_ms), {
    const h = Module.bitHost;
    if (h && h.saveSleep) h.saveSleep({clock_s: clock_s, wall_ms: wall_ms});
});

// Secondi virtuali da cui ripartire dopo uno spegnimento simulato, -1 se non c'è stato
EM_JS(double, host_take_sleep, (void), {
    const h = Module.bitHost;
    const s = h && h.takeSleep ? h.takeSleep() : null;
    if (!s) return -1;
    return s.clock_s + Math.max(0, (Date.now() - s.wall_ms) / 1000);
});

EM_JS(double, host_wall_ms, (void), { return Date.now(); });

// Nota a onda quadra: freq Hz (0 = pausa) per ms millisecondi, tra delay_ms, volume 0..100
EM_JS(void, host_tone, (int freq, int ms, int delay_ms, int volume), {
    const h = Module.bitHost;
    if (h && h.tone) h.tone(freq, ms, delay_ms, volume);
});

/* ---------- Tempo ---------- */

static double s_time_offset_ms;  // salti in avanti (solo per i test automatici)

static double now_ms(void)
{
    return emscripten_get_now() + s_time_offset_ms;
}

static uint32_t tick_cb(void)
{
    return (uint32_t)now_ms();
}

/* ---------- Display ---------- */

static lv_display_t *s_disp;
static uint16_t s_draw_buf[2][HRES * DRAW_LINES];
static uint8_t s_rgba[HRES * VRES * 4];
static bool s_dirty;
static uint32_t s_accent;
static uint8_t s_brightness = 80;
static bool s_screen_on = true;
static bool s_powered_off;
static int s_battery_mv = 3950;

// Stesso cambio di colore di flush_start_cb in components/bsp/bsp_display.c: l'arancione delle grafiche
// (blu a zero, verde a circa metà del rosso) e le sue sfumature verso il nero diventano il colore scelto.
static void apply_accent(uint16_t *px, uint32_t n)
{
    if (!s_accent) {
        return;
    }
    const uint32_t nr = (s_accent >> 16) & 0xFF, ng = (s_accent >> 8) & 0xFF, nb = s_accent & 0xFF;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t c = px[i];
        const uint32_t r = c >> 11, g = (c >> 5) & 0x3F;
        if ((c & 0x1F) || r < 2 || g * 100 < r * 84 || g * 100 > r * 128) {
            continue;
        }
        const uint32_t a = r > 30 ? 30 : r;
        px[i] = (uint16_t)((((nr * a / 30) >> 3) << 11) | (((ng * a / 30) >> 2) << 5) | ((nb * a / 30) >> 3));
    }
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint16_t *px = (uint16_t *)px_map;
    const int w = lv_area_get_width(area);
    const int h = lv_area_get_height(area);
    apply_accent(px, (uint32_t)(w * h));
    for (int y = 0; y < h; y++) {
        uint8_t *out = &s_rgba[((area->y1 + y) * HRES + area->x1) * 4];
        for (int x = 0; x < w; x++) {
            const uint16_t c = *px++;
            const uint8_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
            *out++ = (uint8_t)((r << 3) | (r >> 2));
            *out++ = (uint8_t)((g << 2) | (g >> 4));
            *out++ = (uint8_t)((b << 3) | (b >> 2));
            *out++ = 0xFF;
        }
    }
    s_dirty = true;
    lv_display_flush_ready(disp);
}

lv_display_t *bsp_display(void)
{
    return s_disp;
}

void bsp_display_set_accent(uint32_t rgb)
{
    s_accent = rgb;
}

void bsp_backlight_set(uint8_t percent)
{
    s_brightness = percent > 100 ? 100 : percent;
}

uint8_t bsp_backlight_get(void)
{
    return s_brightness;
}

void bsp_display_power(bool on)
{
    s_screen_on = on;
}

int bsp_battery_mv(void)
{
    return s_battery_mv;
}

// Una sola "attività": LVGL e la pagina girano nello stesso thread
bool bsp_lock(uint32_t timeout_ms)
{
    (void)timeout_ms;
    return true;
}

void bsp_unlock(void)
{
}

i2c_master_bus_handle_t bsp_i2c_bus(void)
{
    return NULL;
}

esp_err_t bsp_init(void)
{
    return ESP_OK;
}

esp_err_t bsp_buttons_init(bsp_button_cb_t cb, void *ctx)
{
    (void)cb;
    (void)ctx;
    return ESP_OK;  // i tasti arrivano dalla pagina con sim_button()
}

void bsp_power_off(void)
{
    s_powered_off = true;
}

void bsp_deep_sleep(void)
{
    s_powered_off = true;  // la pagina mostra il device spento; PWR lo riaccende ricaricando
}

/* ---------- Touch: coda di eventi del puntatore ---------- */

typedef struct {
    int16_t x, y;
    bool pressed;
} touch_t;

#define TOUCH_QUEUE 32
static touch_t s_touch_q[TOUCH_QUEUE];
static int s_touch_head, s_touch_count;
static touch_t s_touch_last;

// Ogni evento della pagina arriva a LVGL in una lettura diversa: anche un clic velocissimo
// (premuto e rilasciato tra due aggiornamenti) viene visto come sul device.
static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    if (s_touch_count) {
        s_touch_last = s_touch_q[s_touch_head];
        s_touch_head = (s_touch_head + 1) % TOUCH_QUEUE;
        s_touch_count--;
    }
    data->point.x = s_touch_last.x;
    data->point.y = s_touch_last.y;
    data->state = s_touch_last.pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    data->continue_reading = s_touch_count > 0;
}

/* ---------- Audio ---------- */

typedef struct {
    uint16_t freq;
    uint16_t ms;
} note_t;

// Le stesse melodie di components/audio/bit_audio.c
static const note_t TAP[] = {{440, 140}};
static const note_t CLICK[] = {{1200, 12}};
static const note_t TICK[] = {{1500, 25}};
static const note_t TICK_ACCENT[] = {{2000, 35}};
static const note_t COIN[] = {{988, 70}, {1319, 180}};
static const note_t LEVEL[] = {{523, 100}, {659, 100}, {784, 100}, {1047, 260}};
static const note_t GOAL[] = {{784, 120}, {0, 40}, {784, 120}, {1047, 120}, {1319, 340}};
static const note_t BUY[] = {{659, 90}, {988, 220}};
static const note_t ERROR_[] = {{196, 220}};
static const note_t REVIVE[] = {{262, 150}, {330, 150}, {392, 150}, {523, 150}, {659, 300}};

typedef struct {
    const note_t *notes;
    int count;
} melody_t;

#define MELODY(a) {a, sizeof(a) / sizeof(a[0])}
static const melody_t MELODIES[] = {
    [BIT_SOUND_TAP] = MELODY(TAP),
    [BIT_SOUND_CLICK] = MELODY(CLICK),
    [BIT_SOUND_TICK] = MELODY(TICK),
    [BIT_SOUND_TICK_ACCENT] = MELODY(TICK_ACCENT),
    [BIT_SOUND_COIN] = MELODY(COIN),
    [BIT_SOUND_LEVEL] = MELODY(LEVEL),
    [BIT_SOUND_GOAL] = MELODY(GOAL),
    [BIT_SOUND_BUY] = MELODY(BUY),
    [BIT_SOUND_ERROR] = MELODY(ERROR_),
    [BIT_SOUND_REVIVE] = MELODY(REVIVE),
};

static bool s_listen;
static bool s_audio_stopped;
static float s_ref_hz = 440.0f;
static uint8_t s_volume = 60;
static double s_sound_until_ms;  // fino a quando suona lo speaker (più l'eco)
static bit_audio_state_t s_audio_state;
static bit_listen_t s_stats;
static int16_t s_block[BLOCK];
static int s_block_len;
static float s_work[PITCH_WORK_LEN(SAMPLE_RATE)];
static float s_history[MEDIAN_LEN];
static int s_hist_pos;

static float median3(float a, float b, float c)
{
    if (a > b) {
        float t = a;
        a = b;
        b = t;
    }
    return c < a ? a : c > b ? b : c;
}

// Come listen_task in components/audio/bit_audio.c, per un blocco di 64 ms
static void analyze_block(void)
{
    bit_audio_state_t st = {.level = pitch_rms(s_block, BLOCK)};
    st.sounding = st.level > SILENCE_RMS;
    float f = st.sounding ? pitch_detect(s_block, BLOCK, SAMPLE_RATE, s_work, PITCH_WORK_LEN(SAMPLE_RATE)) : 0;
    s_history[s_hist_pos] = f;
    s_hist_pos = (s_hist_pos + 1) % MEDIAN_LEN;
    f = median3(s_history[0], s_history[1], s_history[2]);
    if (f > 0) {
        st.freq_hz = f;
        st.note = pitch_nearest_string_ref(f, s_ref_hz);
        st.chroma = pitch_nearest_note(f, s_ref_hz);
    }
    s_audio_state = st;
    if (now_ms() > s_sound_until_ms) {
        s_stats.blocks++;
        s_stats.sounding += st.sounding;
        if (st.freq_hz > 0) {
            s_stats.pitched++;
            s_stats.in_tune += st.chroma.tune != TUNE_RED;
        }
    }
}

esp_err_t bit_audio_init(void)
{
    return ESP_OK;
}

void bit_audio_listen(bool on)
{
    if (on && !s_listen) {
        memset(s_history, 0, sizeof(s_history));
        s_block_len = 0;
    }
    if (!on) {
        memset(&s_audio_state, 0, sizeof(s_audio_state));
    }
    s_listen = on;
}

bit_audio_state_t bit_audio_get(void)
{
    return s_audio_state;
}

void bit_audio_set_reference(float hz)
{
    s_ref_hz = hz;
}

void bit_audio_take_stats(bit_listen_t *out)
{
    *out = s_stats;
    memset(&s_stats, 0, sizeof(s_stats));
}

void bit_audio_set_volume(uint8_t percent)
{
    s_volume = percent > 100 ? 100 : percent;
}

// I suoni si accodano a quelli in corso, come nel task dei suoni del device
void bit_audio_play(bit_sound_t sound)
{
    if (s_audio_stopped || !s_volume || sound >= sizeof(MELODIES) / sizeof(MELODIES[0])) {
        return;
    }
    const double now = now_ms();
    double start = s_sound_until_ms - ECHO_MS > now ? s_sound_until_ms - ECHO_MS : now;
    const melody_t *m = &MELODIES[sound];
    int delay = (int)(start - now);
    for (int i = 0; i < m->count; i++) {
        host_tone(m->notes[i].freq, m->notes[i].ms, delay, s_volume);
        delay += m->notes[i].ms;
    }
    s_sound_until_ms = now + delay + ECHO_MS;
}

void bit_audio_stop(void)
{
    s_audio_stopped = true;
    s_listen = false;
}

void bit_audio_selftest(void)
{
}

/* ---------- Salvataggio e orologio virtuale ---------- */

esp_err_t bit_store_load(bit_state_t *s)
{
    bit_state_t tmp;
    const int len = host_load((uint8_t *)&tmp, sizeof(tmp));
    if (len != (int)sizeof(tmp) || tmp.version != BIT_STATE_VERSION) {
        return ESP_ERR_NOT_FOUND;
    }
    *s = tmp;
    return ESP_OK;
}

esp_err_t bit_store_save(const bit_state_t *s)
{
    host_save((const uint8_t *)s, sizeof(*s));
    return ESP_OK;
}

esp_err_t bit_store_erase(void)
{
    host_erase();
    return ESP_OK;
}

static uint64_t s_base_s;
static double s_start_ms;

void bit_clock_start(uint64_t saved_s)
{
    s_base_s = saved_s;
    // Dopo uno spegnimento simulato il tempo passato da spento conta, come con il timer RTC del device
    const double slept = host_take_sleep();
    if (slept >= 0 && (uint64_t)slept > s_base_s) {
        s_base_s = (uint64_t)slept;
    }
    s_start_ms = now_ms();
}

uint64_t bit_clock_now_s(void)
{
    return s_base_s + (uint64_t)((now_ms() - s_start_ms) / 1000);
}

void bit_clock_prepare_sleep(void)
{
    host_save_sleep((double)bit_clock_now_s(), host_wall_ms());
}

void bit_clock_skip(uint64_t seconds)
{
    s_base_s += seconds;
}

uint32_t bit_clock_day_s(void)
{
#if CONFIG_BIT_DEMO_TIME
    return CONFIG_BIT_DEMO_DAY_S;
#else
    return 24 * 60 * 60;
#endif
}

/* ---------- API per la pagina ---------- */

SIM_API void sim_init(void)
{
    lv_init();
    lv_tick_set_cb(tick_cb);
    s_disp = lv_display_create(HRES, VRES);
    lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(s_disp, s_draw_buf[0], s_draw_buf[1], sizeof(s_draw_buf[0]),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(s_disp, flush_cb);
    lv_indev_t *touch = lv_indev_create();
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch, touch_read_cb);
    lv_indev_set_display(touch, s_disp);
    round_ui_create();
}

// Da chiamare a ogni fotogramma della pagina
SIM_API void sim_step(void)
{
    if (!s_powered_off) {
        lv_timer_handler();
    }
}

// Buffer RGBA 466x466 e se è cambiato dall'ultima volta
SIM_API uint8_t *sim_frame(void)
{
    return s_rgba;
}

SIM_API int sim_frame_dirty(void)
{
    const bool d = s_dirty;
    s_dirty = false;
    return d;
}

SIM_API void sim_pointer(int x, int y, int pressed)
{
    if (s_touch_count == TOUCH_QUEUE) {
        return;
    }
    s_touch_q[(s_touch_head + s_touch_count) % TOUCH_QUEUE] = (touch_t){(int16_t)x, (int16_t)y, pressed != 0};
    s_touch_count++;
}

// button: 0 = PWR, 1 = BOOT; event: 0 = clic, 1 = doppio clic, 2 = tenuto premuto
SIM_API void sim_button(int button, int event)
{
    if (!s_powered_off) {
        round_ui_on_button((bsp_button_t)button, (bsp_button_event_t)event);
    }
}

// Campioni a 16 kHz (microfono o corda simulata): la pagina ne scrive fino a SIM_AUDIO_MAX in questo
// buffer e chiama sim_audio_push(); si analizzano a blocchi di 1024 mentre il Bit ascolta.
#define SIM_AUDIO_MAX 4096
static int16_t s_audio_in[SIM_AUDIO_MAX];

SIM_API int16_t *sim_audio_buffer(void)
{
    return s_audio_in;
}

SIM_API void sim_audio_push(int count)
{
    if (!s_listen || s_audio_stopped) {
        return;
    }
    if (count > SIM_AUDIO_MAX) {
        count = SIM_AUDIO_MAX;
    }
    for (int i = 0; i < count; i++) {
        s_block[s_block_len++] = s_audio_in[i];
        if (s_block_len == BLOCK) {
            analyze_block();
            s_block_len = 0;
        }
    }
}

SIM_API int sim_listening(void)
{
    return s_listen && !s_audio_stopped;
}

SIM_API int sim_screen_on(void)
{
    return s_screen_on && !s_powered_off;
}

SIM_API int sim_powered_off(void)
{
    return s_powered_off;
}

SIM_API int sim_brightness(void)
{
    return s_brightness;
}

SIM_API void sim_set_battery_mv(int mv)
{
    s_battery_mv = mv;
}

// Ultima analisi del suono, per la spia nella pagina: frequenza in Hz (0 = nessuna nota)
SIM_API float sim_audio_freq(void)
{
    return s_audio_state.freq_hz;
}

// Solo per i test automatici: fa scorrere il tempo senza aspettare
SIM_API void sim_advance_ms(double ms)
{
    s_time_offset_ms += ms;
}
