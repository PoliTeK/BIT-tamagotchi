// Salvataggio dello stato del Bit in NVS e orologio virtuale (la scheda AMOLED non ha RTC).
#pragma once

#include <stdint.h>

#include "esp_err.h"
#include "bit_core.h"

#ifdef __cplusplus
extern "C" {
#endif

// Carica lo stato salvato. Se manca, è di un'altra versione o è rovinato, *s resta com'è (i valori iniziali
// li prepara chi chiama) e la funzione restituisce ESP_ERR_NOT_FOUND.
esp_err_t bit_store_load(bit_state_t *s);

esp_err_t bit_store_save(const bit_state_t *s);

// Cancella lo stato salvato (reset del Bit).
esp_err_t bit_store_erase(void);

// Orologio virtuale: secondi trascorsi, ripartendo dal valore salvato. Dopo uno spegnimento simulato
// (deep sleep preparato con bit_clock_prepare_sleep) conta anche il tempo passato da spento.
void bit_clock_start(uint64_t saved_s);
// Da chiamare subito prima del deep sleep.
void bit_clock_prepare_sleep(void);
uint64_t bit_clock_now_s(void);
// Salto in avanti (modalità demo: un giorno con un doppio clic).
void bit_clock_skip(uint64_t seconds);
// Durata di un giorno virtuale: 86400 s, oppure CONFIG_BIT_DEMO_DAY_S in modalità demo.
uint32_t bit_clock_day_s(void);

#ifdef __cplusplus
}
#endif
