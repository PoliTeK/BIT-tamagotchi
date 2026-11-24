// Microfono: ES8311 con esp_codec_dev, I2S in modalità standard a 16 kHz.
// Un task legge blocchi di 1024 campioni (64 ms), ne misura il volume e la frequenza fondamentale
// e pubblica il risultato; l'interfaccia lo legge con bit_audio_get().

#include <math.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "esp_log.h"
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

static const char *TAG = "bit_audio";

static esp_codec_dev_handle_t s_mic;
static volatile bool s_listen;
static bit_audio_state_t s_state;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

static int16_t s_frames[BLOCK * 2];  // stereo: il microfono è sul canale sinistro
static int16_t s_mono[BLOCK];
static float s_work[PITCH_WORK_LEN(SAMPLE_RATE)];

static float median3(float a, float b, float c)
{
    if (a > b) {
        float t = a;
        a = b;
        b = t;
    }
    return c < a ? a : c > b ? b : c;
}

static void publish(const bit_audio_state_t *st)
{
    portENTER_CRITICAL(&s_lock);
    s_state = *st;
    portEXIT_CRITICAL(&s_lock);
}

bit_audio_state_t bit_audio_get(void)
{
    portENTER_CRITICAL(&s_lock);
    bit_audio_state_t st = s_state;
    portEXIT_CRITICAL(&s_lock);
    return st;
}

static void audio_task(void *arg)
{
    float history[MEDIAN_LEN] = {0};
    int hist_pos = 0;
    bool open = false;
    int64_t last_log = 0;

    for (;;) {
        if (!s_listen) {
            if (open) {
                esp_codec_dev_close(s_mic);
                open = false;
                publish(&(bit_audio_state_t){0});
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        if (!open) {
            esp_codec_dev_sample_info_t fs = {
                .sample_rate = SAMPLE_RATE,
                .channel = 2,
                .bits_per_sample = 16,
            };
            if (esp_codec_dev_open(s_mic, &fs) != ESP_CODEC_DEV_OK) {
                ESP_LOGE(TAG, "microfono non disponibile");
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }
            esp_codec_dev_set_in_gain(s_mic, MIC_GAIN_DB);
            open = true;
        }
        if (esp_codec_dev_read(s_mic, s_frames, sizeof(s_frames)) != ESP_CODEC_DEV_OK) {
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
            st.note = pitch_nearest_string(f);
        }
        publish(&st);

        // Nel log due volte al secondo: utile per tarare soglie e guadagno con la chitarra vera
        const int64_t now = esp_log_timestamp();
        if (now - last_log > 500) {
            last_log = now;
            if (st.freq_hz > 0) {
                ESP_LOGI(TAG, "volume %5d  %7.2f Hz  corda %d  %+6.1f cents  %s", st.level, st.freq_hz,
                         6 - st.note.string, st.note.cents,
                         st.note.tune == TUNE_GREEN ? "VERDE" : st.note.tune == TUNE_YELLOW ? "giallo" : "rosso");
            } else {
                ESP_LOGI(TAG, "volume %5d  %s", st.level, st.sounding ? "nessuna nota" : "silenzio");
            }
        }
    }
}

void bit_audio_listen(bool on)
{
    s_listen = on;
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
        .dev_type = ESP_CODEC_DEV_TYPE_IN,
        .codec_if = codec_if,
        .data_if = data_if,
    };
    s_mic = esp_codec_dev_new(&dev_cfg);
    ESP_RETURN_ON_FALSE(s_mic, ESP_FAIL, TAG, "dispositivo audio");

    ESP_RETURN_ON_FALSE(xTaskCreate(audio_task, "bit_audio", 4096, NULL, 4, NULL) == pdPASS, ESP_ERR_NO_MEM, TAG,
                        "task audio");
    ESP_LOGI(TAG, "microfono pronto");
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
