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
#include "net_task.h"
#include "door_task.h"
#include "mqtt_door.h"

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

    /* Queue: SensorTask (producer) -> NetTask (consumer) */
    QueueHandle_t sensor_queue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(sensor_data_t));
    if (sensor_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create sensor queue");
        return;
    }

    ESP_ERROR_CHECK(net_task_start(sensor_queue));
    ESP_ERROR_CHECK(sensor_task_start(sensor_queue));

#if NODE_HAS_SERVO
    /* Living room only: servo (door lock) + MQTT remote control */
    ESP_ERROR_CHECK(servo_init());
    ESP_ERROR_CHECK(door_task_start());
    ESP_ERROR_CHECK(mqtt_door_start());
#endif

    ESP_LOGI(TAG, "All tasks running");
}