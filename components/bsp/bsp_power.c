// Alimentazione, batteria e pulsanti.

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "driver/rtc_io.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "iot_button.h"
#include "button_gpio.h"

#include "bsp.h"
#include "bsp_priv.h"
#include "board_pins.h"

#define LONG_PRESS_MS     2000  // BOOT tenuto premuto
#define PWR_LONG_PRESS_MS 5000  // PWR tenuto premuto: spegnimento, come il tasto di uno smartphone

static const char *TAG = "bsp_power";

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_adc_cali;
static bsp_button_cb_t s_button_cb;
static void *s_button_ctx;
static QueueHandle_t s_button_queue;

typedef struct {
    bsp_button_t button;
    bsp_button_event_t event;
} button_msg_t;

static esp_err_t battery_init(void)
{
    const adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = BAT_ADC_UNIT,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit_cfg, &s_adc), TAG, "ADC");

    const adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(s_adc, BAT_ADC_CHANNEL, &chan_cfg), TAG, "canale ADC");

    const adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id = BAT_ADC_UNIT,
        .chan = BAT_ADC_CHANNEL,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_curve_fitting(&cali_cfg, &s_adc_cali) != ESP_OK) {
        ESP_LOGW(TAG, "ADC non calibrato: la tensione della batteria non sarà disponibile");
        s_adc_cali = NULL;
    }
    return ESP_OK;
}

int bsp_battery_mv(void)
{
    int raw, mv;
    if (!s_adc_cali || adc_oneshot_read(s_adc, BAT_ADC_CHANNEL, &raw) != ESP_OK ||
        adc_cali_raw_to_voltage(s_adc_cali, raw, &mv) != ESP_OK) {
        return -1;
    }
    return mv * BAT_ADC_DIVIDER;
}

void bsp_power_off(void)
{
    ESP_LOGI(TAG, "spegnimento");
    bsp_backlight_set(0);
    gpio_set_level(BAT_EN_PIN, 0);
}

void bsp_deep_sleep(void)
{
    ESP_LOGI(TAG, "spento (deep sleep): si riaccende con il tasto PWR");
    bsp_display_power(false);
    // Il tasto è ancora premuto: si aspetta il rilascio, altrimenti la scheda si risveglierebbe subito
    while (gpio_get_level(BTN_PWR_PIN) == 0) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    // L'alimentazione da batteria resta accesa anche durante il sonno
    gpio_set_level(BAT_EN_PIN, 1);
    gpio_hold_en(BAT_EN_PIN);  // pin LP: il blocco vale anche in deep sleep
    rtc_gpio_init(BTN_PWR_PIN);
    rtc_gpio_set_direction(BTN_PWR_PIN, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(BTN_PWR_PIN);
    rtc_gpio_pullup_en(BTN_PWR_PIN);
    esp_sleep_enable_ext1_wakeup_io(1ULL << BTN_PWR_PIN, ESP_EXT1_WAKEUP_ANY_LOW);
    esp_deep_sleep_start();
}

// Gira nel task di esp_timer, che fa anche da tick a LVGL: qui si accoda e basta.
static void button_event(void *handle, void *data)
{
    button_msg_t msg = {.button = (bsp_button_t)(intptr_t)data};
    switch (iot_button_get_event(handle)) {
        case BUTTON_SINGLE_CLICK:
            msg.event = BSP_BUTTON_CLICK;
            break;
        case BUTTON_DOUBLE_CLICK:
            msg.event = BSP_BUTTON_DOUBLE_CLICK;
            break;
        case BUTTON_LONG_PRESS_START:
            msg.event = BSP_BUTTON_LONG_PRESS;
            break;
        default:
            return;
    }
    xQueueSend(s_button_queue, &msg, 0);
}

static esp_err_t button_add(gpio_num_t pin, bsp_button_t id)
{
    const button_config_t cfg = {
        .long_press_time = id == BSP_BUTTON_PWR ? PWR_LONG_PRESS_MS : LONG_PRESS_MS,
    };
    const button_gpio_config_t gpio_cfg = {
        .gpio_num = pin,
        .active_level = 0,
    };
    button_handle_t btn;
    ESP_RETURN_ON_ERROR(iot_button_new_gpio_device(&cfg, &gpio_cfg, &btn), TAG, "pulsante %d", pin);
    void *data = (void *)(intptr_t)id;
    iot_button_register_cb(btn, BUTTON_SINGLE_CLICK, NULL, button_event, data);
    iot_button_register_cb(btn, BUTTON_DOUBLE_CLICK, NULL, button_event, data);
    iot_button_register_cb(btn, BUTTON_LONG_PRESS_START, NULL, button_event, data);
    return ESP_OK;
}

// Chiama la callback dell'applicazione fuori dal task di esp_timer, così può prendere il lock di LVGL.
static void button_task(void *arg)
{
    // Il tasto PWR è ancora premuto quando la scheda si accende: lo si registra solo dopo il rilascio,
    // altrimenti la stessa pressione verrebbe letta come una pressione lunga.
    while (gpio_get_level(BTN_PWR_PIN) == 0) {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    button_add(BTN_PWR_PIN, BSP_BUTTON_PWR);

    button_msg_t msg;
    for (;;) {
        if (xQueueReceive(s_button_queue, &msg, portMAX_DELAY) == pdTRUE && s_button_cb) {
            s_button_cb(msg.button, msg.event, s_button_ctx);
        }
    }
}

esp_err_t bsp_buttons_init(bsp_button_cb_t cb, void *ctx)
{
    s_button_cb = cb;
    s_button_ctx = ctx;
    s_button_queue = xQueueCreate(8, sizeof(button_msg_t));
    ESP_RETURN_ON_FALSE(s_button_queue, ESP_ERR_NO_MEM, TAG, "coda pulsanti");
    ESP_RETURN_ON_ERROR(button_add(BTN_BOOT_PIN, BSP_BUTTON_BOOT), TAG, "BOOT");
    rtc_gpio_deinit(BTN_PWR_PIN);  // dopo il deep sleep il tasto è ancora un pin RTC

    const gpio_config_t pwr_cfg = {
        .pin_bit_mask = 1ULL << BTN_PWR_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&pwr_cfg), TAG, "PWR");
    return xTaskCreate(button_task, "bsp_buttons", 4096, NULL, 3, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

esp_err_t bsp_power_init(void)
{
    const gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << BAT_EN_PIN,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_hold_dis(BAT_EN_PIN);  // bloccato alto durante il deep sleep
    ESP_RETURN_ON_ERROR(gpio_config(&cfg), TAG, "BAT_EN");
    gpio_set_level(BAT_EN_PIN, 1);
    return battery_init();
}

esp_err_t bsp_init(void)
{
    ESP_RETURN_ON_ERROR(bsp_power_init(), TAG, "alimentazione");
    ESP_RETURN_ON_ERROR(bsp_display_init(), TAG, "display");
    return ESP_OK;
}
