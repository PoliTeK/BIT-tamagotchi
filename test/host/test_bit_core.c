// Test delle regole del Bit: salute, morte e rinascita, punti, livelli.
#include <stdio.h>
#include <stdlib.h>

#include "bit_core.h"

static int s_failed;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            fprintf(stderr, "%s:%d: FALLITO: %s\n", __FILE__, __LINE__, #cond); \
            s_failed++;                                                \
        }                                                              \
    } while (0)

static void train(bit_state_t *s, int minutes, uint32_t points_per_minute)
{
    for (int i = 0; i < minutes; i++) {
        bit_core_add_minute(s, points_per_minute);
    }
}

static void test_defaults(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 2, 3);
    CHECK(s.version == BIT_STATE_VERSION);
    CHECK(s.eyes == 2 && s.mouth == 3);
    CHECK(!s.onboarded && s.points == 0 && s.day == 0);
    CHECK(s.light_level < BIT_SETTING_LEVELS && s.sound_level < BIT_SETTING_LEVELS);
    CHECK(bit_core_health(&s) == BIT_HEALTH_OK);
}

static void test_health_decay(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 0, 0);
    CHECK(bit_core_advance_to_day(&s, 1) == 1);
    CHECK(s.days_inactive == 1 && bit_core_health(&s) == BIT_HEALTH_OK);
    bit_core_advance_to_day(&s, 2);
    CHECK(bit_core_health(&s) == BIT_HEALTH_TIRED);
    bit_core_advance_to_day(&s, 4);
    CHECK(bit_core_health(&s) == BIT_HEALTH_SICK);
    CHECK(bit_core_advance_to_day(&s, 4) == 0);  // stesso giorno: niente cambia
    bit_core_advance_to_day(&s, 6);
    CHECK(bit_core_health(&s) == BIT_HEALTH_DEAD);
}

static void test_goal_resets_inactivity(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 0, 0);
    bit_core_advance_to_day(&s, 3);
    CHECK(bit_core_health(&s) == BIT_HEALTH_TIRED);
    train(&s, BIT_GOAL_MINUTES - 1, 1);
    CHECK(bit_core_health(&s) == BIT_HEALTH_TIRED);  // obiettivo non ancora raggiunto
    train(&s, 1, 1);
    CHECK(s.days_inactive == 0 && bit_core_health(&s) == BIT_HEALTH_OK);
    bit_core_advance_to_day(&s, 4);  // giornata chiusa con l'obiettivo raggiunto
    CHECK(s.days_inactive == 0 && s.minutes_today == 0);
}

static void test_death_loses_points(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 0, 0);
    train(&s, 5, 4);
    CHECK(s.points == 20 && s.points_total == 20);
    bit_core_advance_to_day(&s, 1);
    bit_core_advance_to_day(&s, 7);
    CHECK(bit_core_health(&s) == BIT_HEALTH_DEAD);
    CHECK(s.points == 0);
    CHECK(s.points_total == 20);  // il livello resta
    train(&s, BIT_GOAL_MINUTES, 1);  // rinasce allenandosi
    CHECK(bit_core_health(&s) == BIT_HEALTH_OK);
}

static void test_levels(void)
{
    CHECK(bit_core_level(0) == 0);
    for (uint8_t l = 1; l < BIT_LEVEL_COUNT; l++) {
        CHECK(bit_core_level_points(l) > bit_core_level_points(l - 1));
        CHECK(bit_core_level(bit_core_level_points(l)) == l);
        CHECK(bit_core_level(bit_core_level_points(l) - 1) == l - 1);
    }
    CHECK(bit_core_level(UINT32_MAX) == BIT_LEVEL_COUNT - 1);
    CHECK(bit_core_level_points(200) == bit_core_level_points(BIT_LEVEL_COUNT - 1));
}

static void test_spend(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 0, 0);
    train(&s, 1, 10);
    CHECK(!bit_core_spend(&s, 11) && s.points == 10);
    CHECK(bit_core_spend(&s, 10) && s.points == 0);
    CHECK(s.points_total == 10);
}

int main(void)
{
    test_defaults();
    test_health_decay();
    test_goal_resets_inactivity();
    test_death_loses_points();
    test_levels();
    test_spend();
    if (s_failed) {
        fprintf(stderr, "%d controlli falliti\n", s_failed);
        return EXIT_FAILURE;
    }
    printf("bit_core: tutti i test superati\n");
    return EXIT_SUCCESS;
}
