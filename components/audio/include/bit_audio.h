// Microfono (codec ES8311 su I2S) e analisi del suono per accordatore e training.
#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "pitch.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int level;        // volume (RMS dei campioni, 0..32767)
    bool sounding;    // il volume supera la soglia del silenzio
    float freq_hz;    // frequenza fondamentale, 0 se non riconosciuta
    pitch_note_t note;  // corda più vicina e intonazione, valida se freq_hz > 0
} bit_audio_state_t;

// Codec e task di lettura. Il microfono resta spento finché non serve.
esp_err_t bit_audio_init(void);

// Accende o spegne l'ascolto (per esempio entrando e uscendo dall'accordatore).
void bit_audio_listen(bool on);

// Ultima analisi disponibile. Si può chiamare da qualsiasi task.
bit_audio_state_t bit_audio_get(void);

// Prova di pitch_detect() con segnali sintetici alle frequenze delle corde: scrive i risultati nel log.
void bit_audio_selftest(void);

#ifdef __cplusplus
}
#endif
