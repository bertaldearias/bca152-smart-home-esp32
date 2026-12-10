#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "node_config.h"
#include "dht11.h"
#include "pir.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "BCA152 Smart Home Node");
    ESP_LOGI(TAG, "System starting...");
    ESP_LOGI(TAG, "Room ID: %s", NODE_ROOM);
    ESP_LOGI(TAG, "Has servo: %d", NODE_HAS_SERVO);
    ESP_LOGI(TAG, "DHT model: %s", NODE_DHT_MODEL == 1 ? "DHT11" : "DHT22");

    ESP_ERROR_CHECK(dht11_init());
    ESP_ERROR_CHECK(pir_init());

    while (1) {
        dht11_data_t d;
        esp_err_t err = dht11_read(&d);
        bool motion = pir_motion_detected();

        if (err == ESP_OK) {
            ESP_LOGI(TAG, "[%s] Temperature: %.1f C, Humidity: %.1f %%, Motion: %s",
                     NODE_ROOM, d.temperature, d.humidity,
                     motion ? "DETECTED" : "none");
        } else {
            /* rejected read: never shown as a valid measurement */
            ESP_LOGW(TAG, "[%s] DHT11 read rejected: %s | Motion: %s",
                     NODE_ROOM, esp_err_to_name(err),
                     motion ? "DETECTED" : "none");
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}