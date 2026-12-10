#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "node_config.h"
#include "dht11.h"
#include "pir.h"
#include "ldr.h"
#include "servo.h"
#include "wifi.h"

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
    ESP_ERROR_CHECK(ldr_init());

#if NODE_HAS_SERVO
    ESP_ERROR_CHECK(servo_init());

    /* Temporary startup self-test: unlock, wait, lock again */
    vTaskDelay(pdMS_TO_TICKS(1000));
    servo_unlock();
    vTaskDelay(pdMS_TO_TICKS(1500));
    servo_lock();
#endif

    ESP_ERROR_CHECK(wifi_init());
    if (wifi_wait_connected(15000)) {
        ESP_LOGI(TAG, "Wi-Fi connected (RSSI %d dBm)", wifi_get_rssi());
    } else {
        ESP_LOGW(TAG, "Wi-Fi not connected yet, will keep retrying in background");
    }

    while (1) {
        dht11_data_t d;
        esp_err_t err = dht11_read(&d);
        bool motion = pir_motion_detected();

        int light_raw = 0;
        int light_pct = 0;
        esp_err_t ldr_err = ldr_read(&light_raw, &light_pct);

        if (err == ESP_OK) {
            ESP_LOGI(TAG, "[%s] Temperature: %.1f C, Humidity: %.1f %%",
                     NODE_ROOM, d.temperature, d.humidity);
        } else {
            /* rejected read: never shown as a valid measurement */
            ESP_LOGW(TAG, "[%s] DHT11 read rejected: %s",
                     NODE_ROOM, esp_err_to_name(err));
        }

        ESP_LOGI(TAG, "[%s] Motion: %s", NODE_ROOM,
                 motion ? "DETECTED" : "none");

        if (ldr_err == ESP_OK) {
            ESP_LOGI(TAG, "[%s] Light: %d %% (raw %d)",
                     NODE_ROOM, light_pct, light_raw);
        } else {
            ESP_LOGW(TAG, "[%s] LDR read failed: %s",
                     NODE_ROOM, esp_err_to_name(ldr_err));
        }

        ESP_LOGI(TAG, "[%s] Wi-Fi: %s", NODE_ROOM,
                 wifi_is_connected() ? "connected" : "disconnected");

        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}