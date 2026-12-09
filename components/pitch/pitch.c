// YIN (de Cheveigné e Kawahara, 2002): differenza al quadrato, media cumulativa normalizzata,
// prima valle sotto la soglia, interpolazione parabolica.

#include <math.h>

#include "pitch.h"

#define YIN_THRESHOLD 0.15f

static const int STANDARD_TUNING[6] = {40, 45, 50, 55, 59, 64};  // E2 A2 D3 G3 B3 E4

int pitch_rms(const int16_t *x, int n)
{
    if (n <= 0) {
        return 0;
    }
    uint64_t sum = 0;
    for (int i = 0; i < n; i++) {
        sum += (int32_t)x[i] * x[i];
    }
    return (int)sqrtf((float)(sum / (uint64_t)n));
}

float pitch_detect(const int16_t *x, int n, int sample_rate, float *work, int work_len)
{
    int max_tau = (int)(sample_rate / PITCH_FMIN);
    if (max_tau > n / 2) {
        max_tau = n / 2;
    }
    if (max_tau + 2 > work_len) {
        max_tau = work_len - 2;
    }
    const int min_tau = (int)(sample_rate / PITCH_FMAX) > 2 ? (int)(sample_rate / PITCH_FMAX) : 2;
    const int w = n - max_tau - 1;
    if (w <= 0 || min_tau >= max_tau) {
        return 0;
    }

    // d(tau) = somma dei (x[j] - x[j + tau])^2: interi a 64 bit, nessuna operazione in virgola mobile
    float *d = work;
    d[0] = 1.0f;
    float running = 0;
    for (int tau = 1; tau <= max_tau; tau++) {
        int64_t sum = 0;
        for (int j = 0; j < w; j++) {
            const int32_t v = (int32_t)x[j] - x[j + tau];
            sum += (int64_t)v * v;
        }
        // Media cumulativa normalizzata: d'(tau) = d(tau) * tau / somma(d(1..tau))
        const float dt = (float)sum;
        running += dt;
        d[tau] = running > 0 ? dt * tau / running : 1.0f;
    }

    int tau = -1;
    for (int t = min_tau; t < max_tau; t++) {
        if (d[t] < YIN_THRESHOLD) {
            while (t + 1 < max_tau && d[t + 1] < d[t]) {
                t++;
            }
            tau = t;
            break;
        }
    }
    if (tau < 0) {
        return 0;
    }

    // La valle vera sta tra due campioni: parabola per tre punti
    const float s0 = d[tau - 1], s1 = d[tau], s2 = d[tau + 1];
    const float den = 2.0f * (2.0f * s1 - s2 - s0);
    const float best = den != 0 ? tau + (s2 - s0) / den : tau;
    return sample_rate / best;
}

static float midi_to_hz(int midi, float ref_hz)
{
    return ref_hz * powf(2.0f, (midi - 69) / 12.0f);
}

static tune_t tune_of(float cents)
{
    const float c = fabsf(cents);
    return c <= TUNE_GREEN_CENTS ? TUNE_GREEN : c <= TUNE_YELLOW_CENTS ? TUNE_YELLOW : TUNE_RED;
}

pitch_note_t pitch_nearest_string_ref(float freq_hz, float ref_hz)
{
    pitch_note_t best = {.string = -1};
    float best_abs = INFINITY;
    for (int i = 0; i < 6; i++) {
        const float cents = 1200.0f * log2f(freq_hz / midi_to_hz(STANDARD_TUNING[i], ref_hz));
        if (fabsf(cents) < best_abs) {
            best_abs = fabsf(cents);
            best = (pitch_note_t){.string = i, .midi = STANDARD_TUNING[i], .cents = cents};
        }
    }
    best.tune = tune_of(best.cents);
    return best;
}

pitch_note_t pitch_nearest_string(float freq_hz)
{
    return pitch_nearest_string_ref(freq_hz, 440.0f);
}

pitch_note_t pitch_nearest_note(float freq_hz, float ref_hz)
{
    const float semis = 12.0f * log2f(freq_hz / ref_hz) + 69.0f;
    const int midi = (int)lroundf(semis);
    const float cents = (semis - midi) * 100.0f;
    return (pitch_note_t){.string = -1, .midi = midi, .cents = cents, .tune = tune_of(cents)};
}
