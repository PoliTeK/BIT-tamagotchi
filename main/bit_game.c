// Stato del Bit in memoria, orologio virtuale e salvataggi in NVS.
// Un timer LVGL ogni secondo controlla il cambio di giorno e salva: con modifiche, dopo 2 s di calma;
// comunque una volta al minuto, perché l'orologio (che conta solo a dispositivo acceso) non perda tempo.
#include "bit_game.h"

#include "esp_log.h"
#include "lvgl.h"
#include "sdkconfig.h"

#include "bit_store.h"

#define TICK_MS        1000
#define SAVE_DELAY_MS  2000
#define SAVE_PERIOD_MS 60000

static const char *TAG = "bit_game";

static bit_state_t s_state;
static uint8_t s_default_eyes, s_default_mouth;
static uint32_t s_dirty_since;  // tick LVGL della prima modifica non salvata, 0 = nessuna
static uint32_t s_last_save;

static void defaults(void)
{
    bit_core_defaults(&s_state, s_default_eyes, s_default_mouth);
    s_state.goal_minutes = CONFIG_BIT_GOAL_MINUTES;
}

static void log_state(const char *why)
{
    const bit_state_t *s = &s_state;
    ESP_LOGI(TAG, "%s: giorno %lu, %u giorni senza obiettivo (%s), serie migliore oggi %u/%u min, %lu punti, "
             "livello %u", why, (unsigned long)s->day, s->days_inactive, bit_core_health_name(bit_core_health(s)),
             s->best_today, s->goal_minutes, (unsigned long)s->points, bit_core_level(s->points_total));
}

static void save(void)
{
    s_state.clock_s = bit_clock_now_s();
    bit_store_save(&s_state);
    s_dirty_since = 0;
    s_last_save = lv_tick_get();
}

// Il giorno virtuale è cambiato? Chiude le giornate passate e applica le regole della salute.
static void check_day(void)
{
    const uint32_t day = (uint32_t)(bit_clock_now_s() / bit_clock_day_s());
    if (day > s_state.day) {
        const bit_health_t before = bit_core_health(&s_state);
        bit_core_advance_to_day(&s_state, day);
        log_state("nuovo giorno");
        if (bit_core_health(&s_state) != before) {
            ESP_LOGI(TAG, "il Bit ora %s", bit_core_health_name(bit_core_health(&s_state)));
        }
        bit_game_changed();
    }
}

static void tick_cb(lv_timer_t *t)
{
    check_day();
    if ((s_dirty_since && lv_tick_elaps(s_dirty_since) >= SAVE_DELAY_MS) ||
        lv_tick_elaps(s_last_save) >= SAVE_PERIOD_MS) {
        save();
    }
}

void bit_game_init(uint8_t default_eyes, uint8_t default_mouth)
{
    s_default_eyes = default_eyes;
    s_default_mouth = default_mouth;
    defaults();
    if (bit_store_load(&s_state) == ESP_OK) {
        log_state("stato caricato");
    } else {
        ESP_LOGI(TAG, "nessuno stato salvato: nuovo Bit");
    }
    bit_clock_start(s_state.clock_s);
#if CONFIG_BIT_DEMO_TIME
    ESP_LOGI(TAG, "modalità demo: un giorno dura %lu s, un minuto di pratica %d s, doppio clic su BOOT = giorno dopo",
             (unsigned long)bit_clock_day_s(), CONFIG_BIT_DEMO_MINUTE_S);
#endif
    s_last_save = lv_tick_get();
    lv_timer_create(tick_cb, TICK_MS, NULL);
}

bit_state_t *bit_game_state(void)
{
    return &s_state;
}

void bit_game_changed(void)
{
    if (!s_dirty_since) {
        s_dirty_since = lv_tick_get();
        if (!s_dirty_since) {
            s_dirty_since = 1;
        }
    }
}

void bit_game_save_now(void)
{
    save();
}

void bit_game_skip_day(void)
{
    // Al prossimo inizio di giorno, non 24 ore dopo: così il giorno cambia subito
    const uint64_t now = bit_clock_now_s(), len = bit_clock_day_s();
    bit_clock_skip(len - now % len);
    check_day();
}

void bit_game_reset(void)
{
    bit_store_erase();
    defaults();
    bit_clock_start(0);
    s_dirty_since = 0;
    s_last_save = lv_tick_get();
    ESP_LOGI(TAG, "reset: il Bit riparte da zero");
}

uint32_t bit_game_minute_ms(void)
{
#if CONFIG_BIT_DEMO_TIME
    return CONFIG_BIT_DEMO_MINUTE_S * 1000;
#else
    return 60 * 1000;
#endif
}

void bit_game_prepare_shutdown(void)
{
    save();
    bit_clock_prepare_sleep();
    ESP_LOGI(TAG, "stato salvato prima dello spegnimento");
}
