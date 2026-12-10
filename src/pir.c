#include "pir.h"

#include "driver/gpio.h"
#include "esp_log.h"

#include "node_config.h"

static const char *TAG = "pir";

esp_err_t pir_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << PIN_PIR,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,  /* avoid a floating input */
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        return err;
    }
    ESP_LOGI(TAG, "PIR ready on GPIO%d", PIN_PIR);
    return ESP_OK;
}

bool pir_motion_detected(void)
{
    return gpio_get_level(PIN_PIR) == 1;
}