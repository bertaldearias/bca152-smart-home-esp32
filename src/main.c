#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

#include "node_config.h"
#include "dht11.h"
#include "pir.h"
#include "ldr.h"
#include "servo.h"
#include "wifi.h"
#include "time_sync.h"
#include "sensor_data.h"
#include "sensor_task.h"

#define SENSOR_QUEUE_LENGTH  10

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

    ESP_ERROR_CHECK(time_sync_init());
    if (time_sync_wait(10000)) {
        ESP_LOGI(TAG, "Time synchronized (epoch %lld)", (long long)time_sync_epoch());
    } else {
        ESP_LOGW(TAG, "Time not synced yet, samples will have no timestamp until it is");
    }

    /* Queue: SensorTask (producer) -> consumer */
    QueueHandle_t sensor_queue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(sensor_data_t));
    if (sensor_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create sensor queue");
        return;
    }

    ESP_ERROR_CHECK(sensor_task_start(sensor_queue));

    /* TEMPORARY consumer: print every sample.
     * This will be replaced by the network (InfluxDB) task later. */
    for (;;) {
        sensor_data_t s;
        if (xQueueReceive(sensor_queue, &s, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG, "[%s] epoch=%lld uptime=%lu ms",
                     NODE_ROOM, (long long)s.epoch_s, (unsigned long)s.uptime_ms);

            if (s.dht_valid) {
                ESP_LOGI(TAG, "[%s] Temp: %.1f C | Hum: %.1f %%",
                         NODE_ROOM, s.temperature, s.humidity);
            } else {
                ESP_LOGW(TAG, "[%s] Temp/Hum: INVALID (rejected read)", NODE_ROOM);
            }

            ESP_LOGI(TAG, "[%s] Motion: %s", NODE_ROOM,
                     s.motion ? "DETECTED" : "none");

            if (s.light_valid) {
                ESP_LOGI(TAG, "[%s] Light: %d %% (raw %d)",
                         NODE_ROOM, s.light_pct, s.light_raw);
            } else {
                ESP_LOGW(TAG, "[%s] Light: INVALID", NODE_ROOM);
            }

            ESP_LOGI(TAG, "[%s] Wi-Fi: %s", NODE_ROOM,
                     wifi_is_connected() ? "connected" : "disconnected");
        }
    }
}