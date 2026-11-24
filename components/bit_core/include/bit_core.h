// Stato del Bit e regole del gioco. C puro, senza driver: si compila e si prova anche sul PC (test/host).
//
// Regole dalle risposte a docs/DOMANDE_FASE_B.txt:
// - un minuto di pratica vale se si è suonato per una parte del minuto e quasi sempre intonati;
// - i punti servono sia per il negozio sia per i livelli; i livelli seguono una curva logaritmica
//   (all'inizio si sale in fretta, poi serve sempre più pratica);
// - salute: stanco dopo 2 giorni senza obiettivo, malato dopo 4, morto dopo 6; raggiungendo l'obiettivo
//   (minuti di pratica di fila) guarisce subito. Da morto si riporta in vita spendendo tutti i punti e
//   perdendo metà dei livelli raggiunti.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Cambia ogni volta che cambia la struttura di bit_state_t: uno stato salvato con un'altra versione si scarta.
#define BIT_STATE_VERSION 2

#define BIT_GOAL_MINUTES_DEFAULT 30  // obiettivo del giorno: minuti di pratica validi di fila
#define BIT_POINTS_FREE  10          // punti per minuto valido, pratica libera
#define BIT_POINTS_TEMPO 20          // e a tempo (con il metronomo vale il doppio)
#define BIT_LEVEL_MAX    99
#define BIT_NO_ITEM      0xFF        // nessun accessorio indossato

// Un minuto vale se si è suonato almeno per questa parte del minuto...
#define BIT_PLAY_MIN_PCT 25
// ...e almeno questa parte delle note era intonata
#define BIT_TUNE_MIN_PCT 60

typedef enum {
    BIT_HEALTH_OK,     // da 0 a 2 giorni senza obiettivo
    BIT_HEALTH_TIRED,  // da 2 a 4
    BIT_HEALTH_SICK,   // da 4 a 6
    BIT_HEALTH_DEAD,   // da 6 in poi, finché non lo si riporta in vita
} bit_health_t;

typedef struct {
    uint16_t version;
    uint8_t onboarded;     // personalizzazione fatta: all'avvio si salta il primo avvio
    // Aspetto: indici nelle liste generate da tools/estrai_interfacce.py
    uint8_t color;
    uint8_t eyes;
    uint8_t mouth;
    uint8_t ui_color;      // 0 = arancione originale delle grafiche
    uint8_t item;          // accessorio indossato, BIT_NO_ITEM = nessuno
    // Impostazioni
    uint8_t light;         // luminosità 0..100
    uint8_t volume;        // volume 0..100
    uint8_t goal_minutes;  // obiettivo del giorno
    uint8_t beats;         // metronomo: battiti per misura (2, 3, 4 o 6)
    uint16_t bpm;          // metronomo: battiti al minuto
    uint16_t ref_hz;       // accordatore: frequenza del La4 (440, 432, 430)
    // Punti e oggetti
    uint32_t points;       // spendibili nel negozio
    uint32_t points_total; // accumulati per i livelli (si dimezzano i livelli se il Bit muore)
    uint32_t owned_items;  // un bit per accessorio comprato
    // Tempo e salute
    uint32_t day;          // giorno virtuale corrente
    uint16_t best_today;   // serie più lunga di minuti validi oggi
    uint16_t days_inactive;
    uint8_t dead;          // morto: resta così finché non lo si riporta in vita
    uint8_t reserved[3];
    uint64_t clock_s;      // secondi virtuali trascorsi
} bit_state_t;

// Statistiche dell'ascolto in un minuto (o in una sessione): blocchi di suono analizzati.
typedef struct {
    uint32_t blocks;   // tutti i blocchi
    uint32_t sounding; // con un suono sopra la soglia del silenzio
    uint32_t pitched;  // con una nota riconosciuta
    uint32_t in_tune;  // con una nota intonata
} bit_listen_t;

// Stato di un Bit appena nato, con l'aspetto iniziale indicato.
void bit_core_defaults(bit_state_t *s, uint8_t eyes, uint8_t mouth);

bit_health_t bit_core_health(const bit_state_t *s);
const char *bit_core_health_name(bit_health_t h);

// Porta lo stato al giorno indicato: per ogni giorno passato senza obiettivo cresce l'inattività.
// Restituisce quanti giorni sono passati.
uint32_t bit_core_advance_to_day(bit_state_t *s, uint32_t day);

// Il minuto ascoltato vale come minuto di pratica?
bool bit_core_minute_valid(const bit_listen_t *m);

// Un minuto valido: aggiunge i punti. streak = minuti validi di fila nella sessione, compreso questo.
// Restituisce true se proprio con questo minuto si raggiunge l'obiettivo del giorno.
bool bit_core_add_minute(bit_state_t *s, uint32_t points, uint16_t streak);

// Livello raggiunto con i punti accumulati, e punti necessari per un livello.
uint8_t bit_core_level(uint32_t points_total);
uint32_t bit_core_level_points(uint8_t level);

// Spende punti: false (e nessun cambiamento) se non bastano.
bool bit_core_spend(bit_state_t *s, uint32_t price);

// Riporta in vita il Bit morto: perde tutti i punti e metà dei livelli.
void bit_core_revive(bit_state_t *s);

// Carica della batteria (0..100) dalla tensione in millivolt, con la curva di scarica di una cella Li-ion.
uint8_t bit_core_battery_percent(int mv);

#ifdef __cplusplus
}
#endif
