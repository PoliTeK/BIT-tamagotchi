// Regole del Bit (vedi bit_core.h).
#include "bit_core.h"

#include <math.h>
#include <string.h>

// Curva dei livelli: punti(L) = BASE * (GROWTH^L - 1), cioè livello ~ logaritmo dei punti.
// Con 10 punti al minuto: livello 10 in 5 minuti, 20 in 21, 30 in un'ora e un quarto, 40 in 4 ore e mezza.
#define LEVEL_BASE   20.0
#define LEVEL_GROWTH 1.13

void bit_core_defaults(bit_state_t *s, uint8_t eyes, uint8_t mouth)
{
    memset(s, 0, sizeof(*s));
    s->version = BIT_STATE_VERSION;
    s->eyes = eyes;
    s->mouth = mouth;
    s->item = BIT_NO_ITEM;
    s->light = 100;
    s->volume = 60;
    s->goal_minutes = BIT_GOAL_MINUTES_DEFAULT;
    s->beats = 4;
    s->bpm = 80;
    s->ref_hz = 440;
}

bit_health_t bit_core_health(const bit_state_t *s)
{
    if (s->dead) {
        return BIT_HEALTH_DEAD;
    }
    if (s->days_inactive < 2) {
        return BIT_HEALTH_OK;
    }
    if (s->days_inactive < 4) {
        return BIT_HEALTH_TIRED;
    }
    if (s->days_inactive < 6) {
        return BIT_HEALTH_SICK;
    }
    return BIT_HEALTH_DEAD;
}

const char *bit_core_health_name(bit_health_t h)
{
    static const char *const names[] = {"sta bene", "stanco", "malato", "morto"};
    return h <= BIT_HEALTH_DEAD ? names[h] : "?";
}

uint32_t bit_core_advance_to_day(bit_state_t *s, uint32_t day)
{
    uint32_t passed = 0;
    while (s->day < day) {
        // L'obiettivo, se raggiunto, ha già azzerato l'inattività durante la giornata
        if (s->best_today < s->goal_minutes && s->days_inactive < UINT16_MAX) {
            s->days_inactive++;
        }
        s->best_today = 0;
        s->day++;
        passed++;
        if (s->days_inactive >= 6) {
            s->dead = 1;
        }
    }
    return passed;
}

bool bit_core_minute_valid(const bit_listen_t *m)
{
    if (!m->blocks || !m->pitched) {
        return false;
    }
    return (uint64_t)m->sounding * 100 >= (uint64_t)m->blocks * BIT_PLAY_MIN_PCT &&
           (uint64_t)m->in_tune * 100 >= (uint64_t)m->pitched * BIT_TUNE_MIN_PCT;
}

bool bit_core_add_minute(bit_state_t *s, uint32_t points, uint16_t streak)
{
    s->points += points;
    s->points_total += points;
    if (streak > s->best_today) {
        const bool reached = s->best_today < s->goal_minutes && streak >= s->goal_minutes;
        s->best_today = streak;
        // Obiettivo raggiunto: stanco o malato guarisce subito (da morto serve riportarlo in vita)
        if (reached && !s->dead) {
            s->days_inactive = 0;
        }
        return reached;
    }
    return false;
}

uint32_t bit_core_level_points(uint8_t level)
{
    if (level > BIT_LEVEL_MAX) {
        level = BIT_LEVEL_MAX;
    }
    return (uint32_t)lround(LEVEL_BASE * (pow(LEVEL_GROWTH, level) - 1.0));
}

uint8_t bit_core_level(uint32_t points_total)
{
    uint8_t level = 0;
    while (level < BIT_LEVEL_MAX && points_total >= bit_core_level_points(level + 1)) {
        level++;
    }
    return level;
}

bool bit_core_spend(bit_state_t *s, uint32_t price)
{
    if (s->points < price) {
        return false;
    }
    s->points -= price;
    return true;
}

// Tensione a riposo di una cella Li-ion e carica corrispondente (la scarica non è lineare)
static const struct {
    int mv;
    uint8_t percent;
} BATTERY_CURVE[] = {
    {3300, 0}, {3500, 5}, {3600, 10}, {3700, 25}, {3750, 35}, {3800, 45},
    {3850, 55}, {3900, 65}, {4000, 80}, {4100, 92}, {4180, 100},
};

uint8_t bit_core_battery_percent(int mv)
{
    const int n = sizeof(BATTERY_CURVE) / sizeof(BATTERY_CURVE[0]);
    if (mv <= BATTERY_CURVE[0].mv) {
        return 0;
    }
    for (int i = 1; i < n; i++) {
        if (mv < BATTERY_CURVE[i].mv) {
            const int m0 = BATTERY_CURVE[i - 1].mv, m1 = BATTERY_CURVE[i].mv;
            const int p0 = BATTERY_CURVE[i - 1].percent, p1 = BATTERY_CURVE[i].percent;
            return (uint8_t)(p0 + (p1 - p0) * (mv - m0) / (m1 - m0));
        }
    }
    return 100;
}

void bit_core_revive(bit_state_t *s)
{
    const uint8_t level = bit_core_level(s->points_total);
    s->points = 0;
    s->points_total = bit_core_level_points(level / 2);
    s->days_inactive = 0;
    s->dead = 0;
}
