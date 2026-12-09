// Microfono e speaker: ES8311 con esp_codec_dev, I2S in modalità standard a 16 kHz, un solo dispositivo
// di ingresso e uscita aperto all'avvio.
// - Il task di ascolto legge blocchi di 1024 campioni (64 ms), ne misura volume e frequenza fondamentale,
//   pubblica il risultato (bit_audio_get) e accumula le statistiche per la pratica (bit_audio_take_stats).
// - Il task dei suoni riceve da una coda i suoni da fare e scrive onde quadre verso lo speaker.

#include <math.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"

#include "bit_audio.h"
#include "board_pins.h"
#include "bsp.h"

#define SAMPLE_RATE  16000
#define BLOCK        1024
#define MIC_GAIN_DB  30.0f
#define SILENCE_RMS  250    // sotto questo volume si considera silenzio
#define MEDIAN_LEN   3      // mediana sulle ultime stime: toglie i salti di ottava isolati
#define TONE_AMPL    7000   // ampiezza dell'onda quadra (il volume vero lo decide il codec)
#define TONE_CHUNK   256    // campioni stereo scritti alla volta
#define FADE_SAMPLES 48     // 3 ms di attacco e rilascio, per non fare "clic"
#define ECHO_US      80000  // dopo un suono il microfono ignora ancora 80 ms

static const char *TAG = "bit_audio";

static esp_codec_dev_handle_t s_dev;
static volatile bool s_listen;
static volatile bool s_stopped;
static volatile float s_ref_hz = 440.0f;
static volatile uint8_t s_volume = 60;
static volatile int64_t s_quiet_until;  // fino a quando lo speaker suona (esp_timer, µs)
static bit_audio_state_t s_state;
static bit_listen_t s_stats;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static QueueHandle_t s_sounds;

static int16_t s_frames[BLOCK * 2];  // stereo: il microfono è sul canale sinistro
static int16_t s_mono[BLOCK];
static float s_work[PITCH_WORK_LEN(SAMPLE_RATE)];
static int16_t s_tone[TONE_CHUNK * 2];

typedef struct {
    uint16_t freq;  // Hz, 0 = pausa
    uint16_t ms;
} note_t;

static const note_t TAP[] = {{440, 140}};
static const note_t CLICK[] = {{1200, 12}};
static const note_t TICK[] = {{1500, 25}};
static const note_t TICK_ACCENT[] = {{2000, 35}};
static const note_t COIN[] = {{988, 70}, {1319, 180}};
static const note_t LEVEL[] = {{523, 100}, {659, 100}, {784, 100}, {1047, 260}};
static const note_t GOAL[] = {{784, 120}, {0, 40}, {784, 120}, {1047, 120}, {1319, 340}};
static const note_t BUY[] = {{659, 90}, {988, 220}};
static const note_t ERROR_[] = {{196, 220}};
static const note_t REVIVE[] = {{262, 150}, {330, 150}, {392, 150}, {523, 150}, {659, 300}};

typedef struct {
    const note_t *notes;
    int count;
} melody_t;

#define MELODY(a) {a, sizeof(a) / sizeof(a[0])}
static const melody_t MELODIES[] = {
    [BIT_SOUND_TAP] = MELODY(TAP),
    [BIT_SOUND_CLICK] = MELODY(CLICK),
    [BIT_SOUND_TICK] = MELODY(TICK),
    [BIT_SOUND_TICK_ACCENT] = MELODY(TICK_ACCENT),
    [BIT_SOUND_COIN] = MELODY(COIN),
    [BIT_SOUND_LEVEL] = MELODY(LEVEL),
    [BIT_SOUND_GOAL] = MELODY(GOAL),
    [BIT_SOUND_BUY] = MELODY(BUY),
    [BIT_SOUND_ERROR] = MELODY(ERROR_),
    [BIT_SOUND_REVIVE] = MELODY(REVIVE),
};

static float median3(float a, float b, float c)
{
    if (a > b) {
        float t = a;
        a = b;
        b = t;
    }
    return c < a ? a : c > b ? b : c;
}

static void publish(const bit_audio_state_t *st, bool count)
{
    portENTER_CRITICAL(&s_lock);
    s_state = *st;
    if (count) {
        s_stats.blocks++;
        s_stats.sounding += st->sounding;
        if (st->freq_hz > 0) {
            s_stats.pitched++;
            s_stats.in_tune += st->chroma.tune != TUNE_RED;
        }
    }
    portEXIT_CRITICAL(&s_lock);
}

bit_audio_state_t bit_audio_get(void)
{
    portENTER_CRITICAL(&s_lock);
    bit_audio_state_t st = s_state;
    portEXIT_CRITICAL(&s_lock);
    return st;
}

void bit_audio_take_stats(bit_listen_t *out)
{
    portENTER_CRITICAL(&s_lock);
    *out = s_stats;
    memset(&s_stats, 0, sizeof(s_stats));
    portEXIT_CRITICAL(&s_lock);
}

static void listen_task(void *arg)
{
    float history[MEDIAN_LEN] = {0};
    int hist_pos = 0;
    bool was_listening = false;
    int64_t last_log = 0;

    for (;;) {
        if (!s_listen || s_stopped) {
            if (was_listening) {
                was_listening = false;
                publish(&(bit_audio_state_t){0}, false);
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        if (!was_listening) {
            was_listening = true;
            memset(history, 0, sizeof(history));
        }
        // Lettura e scrittura usano due canali I2S separati: possono procedere insieme
        const int ret = esp_codec_dev_read(s_dev, s_frames, sizeof(s_frames));
        if (ret != ESP_CODEC_DEV_OK) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        for (int i = 0; i < BLOCK; i++) {
            s_mono[i] = s_frames[2 * i];
        }

        bit_audio_state_t st = {.level = pitch_rms(s_mono, BLOCK)};
        st.sounding = st.level > SILENCE_RMS;
        float f = st.sounding ? pitch_detect(s_mono, BLOCK, SAMPLE_RATE, s_work, PITCH_WORK_LEN(SAMPLE_RATE)) : 0;
        history[hist_pos] = f;
        hist_pos = (hist_pos + 1) % MEDIAN_LEN;
        f = median3(history[0], history[1], history[2]);
        if (f > 0) {
            st.freq_hz = f;
            st.note = pitch_nearest_string_ref(f, s_ref_hz);
            st.chroma = pitch_nearest_note(f, s_ref_hz);
        }
        // Mentre suona lo speaker il microfono sente il Bit, non la chitarra: il blocco non conta
        publish(&st, esp_timer_get_time() > s_quiet_until);

        // Nel log due volte al secondo: utile per tarare soglie e guadagno con la chitarra vera
        const int64_t now = esp_log_timestamp();
        if (now - last_log > 500) {
            last_log = now;
            if (st.freq_hz > 0) {
                ESP_LOGI(TAG, "volume %5d  %7.2f Hz  corda %d  %+6.1f cents  %s  (nota %d %+5.1f)", st.level, st.freq_hz,
                         6 - st.note.string, st.note.cents,
                         st.note.tune == TUNE_GREEN ? "VERDE" : st.note.tune == TUNE_YELLOW ? "giallo" : "rosso",
                         st.chroma.midi, st.chroma.cents);
            } else {
                ESP_LOGD(TAG, "volume %5d  %s", st.level, st.sounding ? "nessuna nota" : "silenzio");
            }
        }
    }
}

// Onda quadra di freq Hz per ms millisecondi (freq 0 = silenzio), con attacco e rilascio brevi
static void play_note(const note_t *n)
{
    const int total = SAMPLE_RATE * n->ms / 1000;
    const int period = n->freq ? SAMPLE_RATE / n->freq : 0;
    int done = 0;
    while (done < total && !s_stopped) {
        const int count = total - done < TONE_CHUNK ? total - done : TONE_CHUNK;
        for (int i = 0; i < count; i++) {
            const int t = done + i;
            int v = 0;
            if (period) {
                v = (t % period) < period / 2 ? TONE_AMPL : -TONE_AMPL;
                const int edge = t < total - t ? t : total - t;
                if (edge < FADE_SAMPLES) {
                    v = v * edge / FADE_SAMPLES;
                }
            }
            s_tone[2 * i] = s_tone[2 * i + 1] = (int16_t)v;
        }
        esp_codec_dev_write(s_dev, s_tone, count * 2 * sizeof(int16_t));
        done += count;
    }
}

static void sound_task(void *arg)
{
    bit_sound_t sound;
    for (;;) {
        if (xQueueReceive(s_sounds, &sound, portMAX_DELAY) != pdTRUE || s_stopped || !s_volume) {
            continue;
        }
        const melody_t *m = &MELODIES[sound];
        int ms = 0;
        for (int i = 0; i < m->count; i++) {
            ms += m->notes[i].ms;
        }
        s_quiet_until = esp_timer_get_time() + (int64_t)ms * 1000 + ECHO_US;
        for (int i = 0; i < m->count; i++) {
            play_note(&m->notes[i]);
        }
    }
}

void bit_audio_play(bit_sound_t sound)
{
    if (s_sounds && sound < sizeof(MELODIES) / sizeof(MELODIES[0])) {
        xQueueSend(s_sounds, &sound, 0);
    }
}

void bit_audio_listen(bool on)
{
    s_listen = on;
}

void bit_audio_set_reference(float hz)
{
    s_ref_hz = hz;
}

void bit_audio_set_volume(uint8_t percent)
{
    s_volume = percent > 100 ? 100 : percent;
    if (s_dev) {
        // La scala del codec è logaritmica: sotto il 40% non si sente quasi niente
        esp_codec_dev_set_out_vol(s_dev, s_volume ? 40 + s_volume * 60 / 100 : 0);
    }
}

void bit_audio_stop(void)
{
    s_stopped = true;
    s_listen = false;
    if (s_dev) {
        vTaskDelay(pdMS_TO_TICKS(150));  // il tempo di finire la lettura o il suono in corso
        esp_codec_dev_close(s_dev);
    }
}

esp_err_t bit_audio_init(void)
{
    i2s_chan_handle_t tx = NULL, rx = NULL;
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &tx, &rx), TAG, "canali I2S");
    const i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_PIN_MCLK,
            .bclk = I2S_PIN_BCLK,
            .ws = I2S_PIN_WS,
            .dout = I2S_PIN_DOUT,
            .din = I2S_PIN_DIN,
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(tx, &std_cfg), TAG, "I2S uscita");
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(rx, &std_cfg), TAG, "I2S ingresso");

    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = I2S_NUM_0,
        .rx_handle = rx,
        .tx_handle = tx,
    };
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);
    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = I2C_PORT,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
        .bus_handle = bsp_i2c_bus(),
    };
    const audio_codec_ctrl_if_t *ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();
    ESP_RETURN_ON_FALSE(data_if && ctrl_if && gpio_if, ESP_FAIL, TAG, "interfacce del codec");

    es8311_codec_cfg_t es_cfg = {
        .ctrl_if = ctrl_if,
        .gpio_if = gpio_if,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH,
        .pa_pin = I2S_PIN_PA,
        .use_mclk = true,
    };
    const audio_codec_if_t *codec_if = es8311_codec_new(&es_cfg);
    ESP_RETURN_ON_FALSE(codec_if, ESP_FAIL, TAG, "ES8311");

    esp_codec_dev_cfg_t dev_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT,
        .codec_if = codec_if,
        .data_if = data_if,
    };
    s_dev = esp_codec_dev_new(&dev_cfg);
    ESP_RETURN_ON_FALSE(s_dev, ESP_FAIL, TAG, "dispositivo audio");
    esp_codec_dev_sample_info_t fs = {
        .sample_rate = SAMPLE_RATE,
        .channel = 2,
        .bits_per_sample = 16,
    };
    ESP_RETURN_ON_FALSE(esp_codec_dev_open(s_dev, &fs) == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "apertura del codec");
    esp_codec_dev_set_in_gain(s_dev, MIC_GAIN_DB);
    bit_audio_set_volume(s_volume);

    s_sounds = xQueueCreate(6, sizeof(bit_sound_t));
    ESP_RETURN_ON_FALSE(s_sounds, ESP_ERR_NO_MEM, TAG, "coda dei suoni");
    ESP_RETURN_ON_FALSE(xTaskCreate(listen_task, "bit_ascolto", 4096, NULL, 4, NULL) == pdPASS, ESP_ERR_NO_MEM, TAG,
                        "task ascolto");
    ESP_RETURN_ON_FALSE(xTaskCreate(sound_task, "bit_suoni", 3072, NULL, 5, NULL) == pdPASS, ESP_ERR_NO_MEM, TAG,
                        "task suoni");
    ESP_LOGI(TAG, "microfono e speaker pronti");
    return ESP_OK;
}

void bit_audio_selftest(void)
{
    static const float freqs[] = {82.41f, 110.00f, 146.83f, 196.00f, 246.94f, 329.63f, 80.0f, 115.0f};
    for (size_t k = 0; k < sizeof(freqs) / sizeof(freqs[0]); k++) {
        // Suono simile a una corda: fondamentale più due armoniche, con un po' di rumore
        uint32_t seed = 12345;
        for (int i = 0; i < BLOCK; i++) {
            const float t = (float)i / SAMPLE_RATE;
            const float w = 2.0f * (float)M_PI * freqs[k] * t;
            seed = seed * 1103515245u + 12345u;
            const float noise = ((int)(seed >> 16 & 0x7FFF) - 16384) / 16384.0f;
            s_mono[i] = (int16_t)(8000 * sinf(w) + 5000 * sinf(2 * w) + 2500 * sinf(3 * w) + 300 * noise);
        }
        const int64_t t0 = esp_log_timestamp();
        const float f = pitch_detect(s_mono, BLOCK, SAMPLE_RATE, s_work, PITCH_WORK_LEN(SAMPLE_RATE));
        const int ms = (int)(esp_log_timestamp() - t0);
        const pitch_note_t n = pitch_nearest_string(f);
        ESP_LOGI(TAG, "prova %7.2f Hz -> %7.2f Hz (%+.2f cents dalla corda %d, %s) in %d ms", freqs[k], f,
                 n.cents, 6 - n.string, n.tune == TUNE_GREEN ? "verde" : n.tune == TUNE_YELLOW ? "giallo" : "rosso",
                 ms);
    }
}
