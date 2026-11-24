// Stato del Bit e regole del gioco. C puro, senza driver: si compila e si prova anche sul PC (test/host).
//
// Le regole (soglie dei giorni, punti, livelli) sono provvisorie: vengono da docs/SPECIFICHE.md e si
// aggiornano quando arrivano le risposte al questionario docs/DOMANDE_FASE_B.txt.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Cambia ogni volta che cambia la struttura di bit_state_t: uno stato salvato con un'altra versione si scarta.
#define BIT_STATE_VERSION 1

#define BIT_GOAL_MINUTES 30  // minuti validi al giorno perché la giornata conti
#define BIT_LEVEL_COUNT  7   // livelli 0..6 (percorso a sei caselle)
#define BIT_SETTING_LEVELS 3 // luce e volume: tre livelli (0, 1, 2)

typedef enum {
    BIT_HEALTH_OK,     // da 0 a 2 giorni senza allenamento
    BIT_HEALTH_TIRED,  // da 2 a 4
    BIT_HEALTH_SICK,   // da 4 a 6
    BIT_HEALTH_DEAD,   // da 6 in poi
} bit_health_t;

typedef struct {
    uint16_t version;
    uint8_t onboarded;     // personalizzazione fatta: all'avvio si salta il primo avvio
    // Aspetto: indici nelle liste generate da tools/estrai_interfacce.py
    uint8_t color;
    uint8_t eyes;
    uint8_t mouth;
    uint8_t ui_color;      // 0 = arancione originale delle grafiche
    uint8_t accessory;     // 0 = nessuno
    // Impostazioni
    uint8_t light_level;   // 0..2
    uint8_t sound_level;   // 0..2
    // Punti e oggetti
    uint32_t points;       // spendibili nel negozio
    uint32_t points_total; // guadagnati da sempre: decidono il livello
    uint32_t owned_items;  // un bit per oggetto del negozio
    // Tempo e salute
    uint32_t day;          // giorno virtuale corrente
    uint16_t minutes_today;
    uint16_t days_inactive;
    uint64_t clock_s;      // secondi virtuali trascorsi (solo a dispositivo acceso)
} bit_state_t;

// Stato di un Bit appena nato, con l'aspetto iniziale indicato.
void bit_core_defaults(bit_state_t *s, uint8_t eyes, uint8_t mouth);

bit_health_t bit_core_health(const bit_state_t *s);
const char *bit_core_health_name(bit_health_t h);

// Porta lo stato al giorno indicato: per ogni giorno passato chiude la giornata (obiettivo raggiunto o no).
// Restituisce quanti giorni sono passati.
uint32_t bit_core_advance_to_day(bit_state_t *s, uint32_t day);

// Un minuto valido di allenamento: aggiunge i punti indicati.
void bit_core_add_minute(bit_state_t *s, uint32_t points);

// Livello (0..BIT_LEVEL_COUNT-1) raggiunto con i punti totali, e punti totali richiesti da un livello.
uint8_t bit_core_level(uint32_t points_total);
uint32_t bit_core_level_points(uint8_t level);

// Spende punti: false (e nessun cambiamento) se non bastano.
bool bit_core_spend(bit_state_t *s, uint32_t price);

#ifdef __cplusplus
}
#endif
