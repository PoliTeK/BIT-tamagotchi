// Audio del Bit: microfono e speaker sul codec ES8311 (I2S).
// - ascolto: un task analizza blocchi di 64 ms (volume, frequenza, corda e nota più vicine) per
//   accordatore e pratica, e accumula le statistiche dei minuti di pratica;
// - suoni: brevi melodie a onda quadra (tocco sul Bit, metronomo, punti, livello...) con il volume
//   scelto nelle impostazioni.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "bit_core.h"
#include "pitch.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int level;          // volume (RMS dei campioni, 0..32767)
    bool sounding;      // il volume supera la soglia del silenzio
    float freq_hz;      // frequenza fondamentale, 0 se non riconosciuta
    pitch_note_t note;  // corda più vicina e intonazione, valida se freq_hz > 0
    pitch_note_t chroma;  // nota della scala più vicina, valida se freq_hz > 0
} bit_audio_state_t;

typedef enum {
    BIT_SOUND_TAP,           // tocco sul Bit: un suono monotono
    BIT_SOUND_CLICK,         // pulsante
    BIT_SOUND_TICK,          // metronomo
    BIT_SOUND_TICK_ACCENT,   // metronomo, primo battito della misura
    BIT_SOUND_COIN,          // minuto valido: punti
    BIT_SOUND_LEVEL,         // livello nuovo
    BIT_SOUND_GOAL,          // obiettivo del giorno raggiunto
    BIT_SOUND_BUY,           // acquisto
    BIT_SOUND_ERROR,         // azione non possibile
    BIT_SOUND_REVIVE,        // il Bit torna in vita
} bit_sound_t;

// Codec, task di ascolto e di riproduzione. Il microfono resta spento finché non serve.
esp_err_t bit_audio_init(void);

// Accende o spegne l'ascolto (accordatore e pratica).
void bit_audio_listen(bool on);

// Ultima analisi disponibile. Si può chiamare da qualsiasi task.
bit_audio_state_t bit_audio_get(void);

// Frequenza del La4 per corde e note (440 Hz se non indicata).
void bit_audio_set_reference(float hz);

// Statistiche dell'ascolto dall'ultima chiamata (poi si azzerano). I blocchi in cui suona lo speaker
// non contano, così il metronomo non viene scambiato per la chitarra.
void bit_audio_take_stats(bit_listen_t *out);

// Volume dello speaker, 0..100 (0 = muto).
void bit_audio_set_volume(uint8_t percent);

// Suona in sottofondo (si accoda ai suoni già in corso, fino a qualche suono).
void bit_audio_play(bit_sound_t sound);

// Prima dello spegnimento: ferma ascolto e suoni e spegne l'amplificatore.
void bit_audio_stop(void);

// Prova di pitch_detect() con segnali sintetici alle frequenze delle corde: scrive i risultati nel log.
void bit_audio_selftest(void);

#ifdef __cplusplus
}
#endif
