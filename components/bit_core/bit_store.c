// Stato del Bit in NVS (un solo blob con versione e CRC) e orologio virtuale basato su esp_timer.
#include "bit_store.h"

#include <string.h>

#include "esp_log.h"
#include "esp_rom_crc.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "bit_store";
static const char *NS = "bit";
static const char *KEY = "state";

typedef struct {
    bit_state_t state;
    uint32_t crc;
} stored_t;

static bool s_nvs_ready;

static esp_err_t nvs_ready(void)
{
    if (s_nvs_ready) {
        return ESP_OK;
    }
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "partizione NVS da riformattare");
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    s_nvs_ready = (err == ESP_OK);
    return err;
}

static uint32_t crc_of(const bit_state_t *s)
{
    return esp_rom_crc32_le(0, (const uint8_t *)s, sizeof(*s));
}

esp_err_t bit_store_load(bit_state_t *s)
{
    esp_err_t err = nvs_ready();
    if (err != ESP_OK) {
        return err;
    }
    nvs_handle_t h;
    err = nvs_open(NS, NVS_READONLY, &h);
    if (err != ESP_OK) {
        return ESP_ERR_NOT_FOUND;
    }
    stored_t st;
    size_t len = sizeof(st);
    err = nvs_get_blob(h, KEY, &st, &len);
    nvs_close(h);
    if (err != ESP_OK || len != sizeof(st)) {
        return ESP_ERR_NOT_FOUND;
    }
    if (st.state.version != BIT_STATE_VERSION || st.crc != crc_of(&st.state)) {
        ESP_LOGW(TAG, "stato salvato non valido (versione %u): si riparte da zero", st.state.version);
        return ESP_ERR_NOT_FOUND;
    }
    *s = st.state;
    return ESP_OK;
}

esp_err_t bit_store_save(const bit_state_t *s)
{
    esp_err_t err = nvs_ready();
    if (err != ESP_OK) {
        return err;
    }
    stored_t st = {.state = *s};
    st.crc = crc_of(&st.state);
    nvs_handle_t h;
    err = nvs_open(NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = nvs_set_blob(h, KEY, &st, sizeof(st));
        if (err == ESP_OK) {
            err = nvs_commit(h);
        }
        nvs_close(h);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "salvataggio non riuscito: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t bit_store_erase(void)
{
    esp_err_t err = nvs_ready();
    if (err != ESP_OK) {
        return err;
    }
    nvs_handle_t h;
    err = nvs_open(NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        nvs_erase_key(h, KEY);
        err = nvs_commit(h);
        nvs_close(h);
    }
    return err;
}

/* ---------- Orologio virtuale ---------- */

static uint64_t s_base_s;    // secondi salvati all'avvio più i salti
static int64_t s_start_us;   // esp_timer all'avvio dell'orologio

void bit_clock_start(uint64_t saved_s)
{
    s_base_s = saved_s;
    s_start_us = esp_timer_get_time();
}

uint64_t bit_clock_now_s(void)
{
    return s_base_s + (uint64_t)((esp_timer_get_time() - s_start_us) / 1000000);
}

void bit_clock_skip(uint64_t seconds)
{
    s_base_s += seconds;
}

uint32_t bit_clock_day_s(void)
{
#if CONFIG_BIT_DEMO_TIME
    return CONFIG_BIT_DEMO_DAY_S;
#else
    return 24 * 60 * 60;
#endif
}
