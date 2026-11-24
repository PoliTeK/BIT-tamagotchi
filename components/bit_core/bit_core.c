// Regole del Bit. Valori provvisori da docs/SPECIFICHE.md (vedi bit_core.h).
#include "bit_core.h"

#include <string.h>

// Punti totali per raggiungere ogni livello: crescono in modo esponenziale (brand identity, pagina 145).
static const uint32_t LEVEL_POINTS[BIT_LEVEL_COUNT] = {0, 10, 30, 70, 150, 310, 630};

void bit_core_defaults(bit_state_t *s, uint8_t eyes, uint8_t mouth)
{
    memset(s, 0, sizeof(*s));
    s->version = BIT_STATE_VERSION;
    s->eyes = eyes;
    s->mouth = mouth;
    s->light_level = BIT_SETTING_LEVELS - 1;
    s->sound_level = 1;
}

bit_health_t bit_core_health(const bit_state_t *s)
{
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
        if (s->minutes_today >= BIT_GOAL_MINUTES) {
            s->days_inactive = 0;
        } else if (s->days_inactive < UINT16_MAX) {
            s->days_inactive++;
        }
        s->minutes_today = 0;
        s->day++;
        passed++;
        // Morte: si perdono i punti, il Bit resta
        if (bit_core_health(s) == BIT_HEALTH_DEAD) {
            s->points = 0;
        }
    }
    return passed;
}

void bit_core_add_minute(bit_state_t *s, uint32_t points)
{
    if (s->minutes_today < UINT16_MAX) {
        s->minutes_today++;
    }
    s->points += points;
    s->points_total += points;
    // Obiettivo del giorno raggiunto: il Bit guarisce (e, se era morto, rinasce) subito
    if (s->minutes_today >= BIT_GOAL_MINUTES) {
        s->days_inactive = 0;
    }
}

uint8_t bit_core_level(uint32_t points_total)
{
    uint8_t level = 0;
    while (level + 1 < BIT_LEVEL_COUNT && points_total >= LEVEL_POINTS[level + 1]) {
        level++;
    }
    return level;
}

uint32_t bit_core_level_points(uint8_t level)
{
    return LEVEL_POINTS[level < BIT_LEVEL_COUNT ? level : BIT_LEVEL_COUNT - 1];
}

bool bit_core_spend(bit_state_t *s, uint32_t price)
{
    if (s->points < price) {
        return false;
    }
    s->points -= price;
    return true;
}
