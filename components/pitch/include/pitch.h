// Rilevamento della frequenza fondamentale (f0) e confronto con le corde della chitarra.
// C puro, senza dipendenze dall'hardware: si può provare anche sul PC.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PITCH_FMIN 60.0f    // sotto il Mi basso in Drop C
#define PITCH_FMAX 1000.0f

// Spazio di lavoro per pitch_detect(): almeno sample_rate / PITCH_FMIN + 2 valori.
#define PITCH_WORK_LEN(sample_rate) ((sample_rate) / 60 + 2)

// Frequenza fondamentale di x[0..n-1] in Hz con l'algoritmo YIN, 0 se il suono non ha un'altezza chiara.
// La parte pesante (le differenze al quadrato) è tutta in aritmetica intera: l'ESP32-C6 non ha FPU.
float pitch_detect(const int16_t *x, int n, int sample_rate, float *work, int work_len);

// Volume del frammento: valore efficace (RMS) dei campioni, da 0 a 32767.
int pitch_rms(const int16_t *x, int n);

typedef enum {
    TUNE_RED,     // stonato: più di TUNE_YELLOW_CENTS
    TUNE_YELLOW,  // quasi: tra TUNE_GREEN_CENTS e TUNE_YELLOW_CENTS
    TUNE_GREEN,   // intonato
} tune_t;

#define TUNE_GREEN_CENTS  5.0f
#define TUNE_YELLOW_CENTS 20.0f

typedef struct {
    int string;     // corda più vicina, 0 = Mi basso ... 5 = Mi cantino
    int midi;       // nota MIDI della corda
    float cents;    // scostamento: negativo = calante, positivo = crescente
    tune_t tune;
} pitch_note_t;

// Corda dell'accordatura standard (E2 A2 D3 G3 B3 E4) più vicina a freq_hz, con il La4 a 440 Hz.
pitch_note_t pitch_nearest_string(float freq_hz);

// Come sopra, con il La4 a ref_hz (per esempio 432 o 430 Hz).
pitch_note_t pitch_nearest_string_ref(float freq_hz, float ref_hz);

// Nota della scala temperata più vicina (string = -1): per la pratica conta essere intonati su qualsiasi nota.
pitch_note_t pitch_nearest_note(float freq_hz, float ref_hz);

#ifdef __cplusplus
}
#endif
