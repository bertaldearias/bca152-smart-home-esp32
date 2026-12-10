#include "dht11.h"

#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "node_config.h"

static const char *TAG = "dht11";

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

/* Wait while the pin stays at 'level'.
 * Returns how long (us) it stayed there, or -1 on timeout. */
static int wait_while_level(int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(PIN_DHT) == level) {
        if ((esp_timer_get_time() - start) > timeout_us) {
            return -1;
        }
    }
    return (int)(esp_timer_get_time() - start);
}

esp_err_t dht11_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << PIN_DHT,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,   /* open-drain, line can be read back */
        .pull_up_en = GPIO_PULLUP_ENABLE,    /* backup pull-up */
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        return err;
    }
    gpio_set_level(PIN_DHT, 1);  /* release the line (idle high) */
    ESP_LOGI(TAG, "DHT11 ready on GPIO%d", PIN_DHT);
    return ESP_OK;
}

esp_err_t dht11_read(dht11_data_t *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t data[5] = {0};

    /* Start signal: pull low >= 18 ms, then release.
     * Busy delay is used because the FreeRTOS tick (10 ms) is too coarse. */
    gpio_set_level(PIN_DHT, 0);
    esp_rom_delay_us(20000);
    gpio_set_level(PIN_DHT, 1);
    esp_rom_delay_us(30);

    esp_err_t result = ESP_OK;

    /* Timing-critical part (~4 ms): no interrupts allowed */
    portENTER_CRITICAL(&s_mux);

    if (wait_while_level(1, 100) < 0 ||   /* wait for sensor to pull low  */
        wait_while_level(0, 100) < 0 ||   /* sensor response low (~80 us) */
        wait_while_level(1, 100) < 0) {   /* sensor response high (~80 us) */
        result = ESP_ERR_TIMEOUT;
    } else {
        for (int i = 0; i < 40; i++) {
            if (wait_while_level(0, 80) < 0) {          /* bit start (~50 us low) */
                result = ESP_ERR_TIMEOUT;
                break;
            }
            int high_us = wait_while_level(1, 100);     /* 26-28 us = 0, ~70 us = 1 */
            if (high_us < 0) {
                result = ESP_ERR_TIMEOUT;
                break;
            }
            data[i / 8] <<= 1;
            if (high_us > 40) {
                data[i / 8] |= 1;
            }
        }
    }

    portEXIT_CRITICAL(&s_mux);

    if (result != ESP_OK) {
        return result;
    }

    uint8_t checksum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (checksum != data[4]) {
        return ESP_ERR_INVALID_CRC;
    }

    out->humidity = data[0] + data[1] * 0.1f;
    out->temperature = data[2] + data[3] * 0.1f;
    return ESP_OK;
}