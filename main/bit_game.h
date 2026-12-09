// Il Bit in memoria: carica lo stato salvato, fa scorrere i giorni e salva le modifiche.
// Tutte le funzioni vanno chiamate con il lock di LVGL preso (bsp_lock), come l'interfaccia.
#pragma once

#include "bit_core.h"

#ifdef __cplusplus
extern "C" {
#endif

// Carica lo stato (o ne crea uno nuovo con l'aspetto iniziale) e avvia l'orologio e i salvataggi.
void bit_game_init(uint8_t default_eyes, uint8_t default_mouth);

bit_state_t *bit_game_state(void);

// Lo stato è cambiato: verrà salvato a breve (dopo 2 s senza altre modifiche).
void bit_game_changed(void);

// Salva subito (per esempio prima di spegnere).
void bit_game_save_now(void);

// Modalità demo: fa passare subito un giorno virtuale.
void bit_game_skip_day(void);

// Reset del Bit: cancella lo stato salvato e riparte da zero (torna il primo avvio).
void bit_game_reset(void);

// Durata di un minuto di pratica in millisecondi (più breve in modalità demo).
uint32_t bit_game_minute_ms(void);

// Salva tutto e prepara l'orologio a contare anche da spento (prima di bsp_deep_sleep).
void bit_game_prepare_shutdown(void);

#ifdef __cplusplus
}
#endif
