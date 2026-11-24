// Test delle regole del Bit: salute, morte e rinascita, minuti validi, punti, livelli.
#include <stdio.h>
#include <stdlib.h>

#include "bit_core.h"

static int s_failed;

#define CHECK(cond)                                                             \
    do {                                                                        \
        if (!(cond)) {                                                          \
            fprintf(stderr, "%s:%d: FALLITO: %s\n", __FILE__, __LINE__, #cond); \
            s_failed++;                                                         \
        }                                                                       \
    } while (0)

// Una sessione di minuti validi di fila; restituisce true se l'obiettivo è stato raggiunto
static bool train(bit_state_t *s, int minutes, uint32_t points_per_minute)
{
    bool reached = false;
    for (int i = 1; i <= minutes; i++) {
        reached |= bit_core_add_minute(s, points_per_minute, (uint16_t)i);
    }
    return reached;
}

static void test_defaults(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 2, 3);
    CHECK(s.version == BIT_STATE_VERSION);
    CHECK(s.eyes == 2 && s.mouth == 3);
    CHECK(!s.onboarded && s.points == 0 && s.day == 0 && !s.dead);
    CHECK(s.item == BIT_NO_ITEM);
    CHECK(s.goal_minutes == BIT_GOAL_MINUTES_DEFAULT);
    CHECK(s.light <= 100 && s.volume <= 100 && s.bpm > 0 && s.ref_hz == 440);
    CHECK(bit_core_health(&s) == BIT_HEALTH_OK);
}

static void test_minute_valid(void)
{
    bit_listen_t m = {.blocks = 100, .sounding = 50, .pitched = 40, .in_tune = 30};
    CHECK(bit_core_minute_valid(&m));            // 50% suonato, 75% intonato
    m.in_tune = 20;
    CHECK(!bit_core_minute_valid(&m));           // 50% intonato: troppo poco
    m = (bit_listen_t){.blocks = 100, .sounding = 10, .pitched = 10, .in_tune = 10};
    CHECK(!bit_core_minute_valid(&m));           // suonato solo il 10% del minuto
    m = (bit_listen_t){0};
    CHECK(!bit_core_minute_valid(&m));           // silenzio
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
    CHECK(bit_core_health(&s) == BIT_HEALTH_DEAD && s.dead);
}

static void test_goal(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 0, 0);
    s.goal_minutes = 5;
    bit_core_advance_to_day(&s, 3);
    CHECK(bit_core_health(&s) == BIT_HEALTH_TIRED);
    CHECK(!train(&s, 4, 1));                     // 4 minuti di fila: non basta
    CHECK(bit_core_health(&s) == BIT_HEALTH_TIRED);
    CHECK(train(&s, 5, 1));                      // nuova sessione da 5: obiettivo
    CHECK(s.days_inactive == 0 && bit_core_health(&s) == BIT_HEALTH_OK);
    CHECK(!train(&s, 6, 1));                     // già raggiunto oggi
    bit_core_advance_to_day(&s, 4);              // giornata chiusa con l'obiettivo
    CHECK(s.days_inactive == 0 && s.best_today == 0);
    bit_core_advance_to_day(&s, 5);              // giornata senza obiettivo
    CHECK(s.days_inactive == 1);
}

static void test_death_and_revive(void)
{
    bit_state_t s;
    bit_core_defaults(&s, 0, 0);
    train(&s, 3, 100);
    const uint8_t level = bit_core_level(s.points_total);
    CHECK(level >= 4);
    bit_core_advance_to_day(&s, 7);
    CHECK(bit_core_health(&s) == BIT_HEALTH_DEAD);
    CHECK(s.points == 300);                      // i punti si perdono solo riportandolo in vita
    train(&s, BIT_GOAL_MINUTES_DEFAULT, 1);      // allenarsi da morto non basta
    CHECK(bit_core_health(&s) == BIT_HEALTH_DEAD);
    bit_core_revive(&s);
    CHECK(bit_core_health(&s) == BIT_HEALTH_OK && !s.dead && s.days_inactive == 0);
    CHECK(s.points == 0);
    CHECK(bit_core_level(s.points_total) == level / 2);
}

static void test_levels(void)
{
    CHECK(bit_core_level(0) == 0);
    for (uint8_t l = 1; l <= BIT_LEVEL_MAX; l++) {
        CHECK(bit_core_level_points(l) > bit_core_level_points(l - 1));
        CHECK(bit_core_level(bit_core_level_points(l)) == l);
        CHECK(bit_core_level(bit_core_level_points(l) - 1) == l - 1);
    }
    // Curva logaritmica: ogni livello costa più del precedente
    for (uint8_t l = 2; l <= BIT_LEVEL_MAX; l++) {
        CHECK(bit_core_level_points(l) - bit_core_level_points(l - 1) >=
              bit_core_level_points(l - 1) - bit_core_level_points(l - 2));
    }
    CHECK(bit_core_level(UINT32_MAX) == BIT_LEVEL_MAX);
}

static void test_battery(void)
{
    CHECK(bit_core_battery_percent(3000) == 0);
    CHECK(bit_core_battery_percent(4300) == 100);
    CHECK(bit_core_battery_percent(3800) == 45);
    int last = 0;
    for (int mv = 3200; mv <= 4300; mv += 10) {
        const int p = bit_core_battery_percent(mv);
        CHECK(p >= last && p <= 100);  // sale sempre con la tensione
        last = p;
    }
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
    test_minute_valid();
    test_health_decay();
    test_goal();
    test_death_and_revive();
    test_levels();
    test_spend();
    test_battery();
    if (s_failed) {
        fprintf(stderr, "%d controlli falliti\n", s_failed);
        return EXIT_FAILURE;
    }
    printf("bit_core: tutti i test superati\n");
    return EXIT_SUCCESS;
}
