#include "net_task.h"

#include "freertos/task.h"
#include "esp_log.h"

#include "node_config.h"
#include "sensor_data.h"
#include "wifi.h"
#include "influx.h"

#define NET_TASK_STACK   6144   /* HTTP client needs more stack than a simple task */
#define NET_TASK_PRIO    1      /* lower than SensorTask: sensing must not wait for the network */
#define STATS_EVERY      30     /* print a summary every N samples */

static const char *TAG = "net_task";

static QueueHandle_t s_queue = NULL;

static void net_task(void *arg)
{
    uint32_t received = 0;
    uint32_t sent = 0;
    uint32_t failed = 0;      /* HTTP / InfluxDB error */
    uint32_t skipped = 0;     /* Wi-Fi down or no timestamp */

    for (;;) {
        sensor_data_t s;

        /* Blocked state: no CPU is used until SensorTask sends a sample. */
        if (xQueueReceive(s_queue, &s, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        received++;

        if (!s.dht_valid) {
            ESP_LOGW(TAG, "[%s] Temp/Hum rejected (not sent as valid data)", NODE_ROOM);
        }

        if (!wifi_is_connected()) {
            skipped++;
            ESP_LOGW(TAG, "[%s] Wi-Fi down, sample dropped", NODE_ROOM);
        } else if (s.epoch_s == 0) {
            skipped++;
            ESP_LOGW(TAG, "[%s] Clock not synced, sample dropped", NODE_ROOM);
        } else if (influx_write_sample(&s, wifi_get_rssi()) == ESP_OK) {
            sent++;
        } else {
            failed++;
        }

        if (received % STATS_EVERY == 0) {
            ESP_LOGI(TAG, "[%s] Stats: received=%lu sent=%lu failed=%lu skipped=%lu",
                     NODE_ROOM,
                     (unsigned long)received, (unsigned long)sent,
                     (unsigned long)failed, (unsigned long)skipped);
        }
    }
}

esp_err_t net_task_start(QueueHandle_t in_queue)
{
    if (in_queue == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    s_queue = in_queue;

    BaseType_t ok = xTaskCreate(net_task, "NetTask",
                                NET_TASK_STACK, NULL,
                                NET_TASK_PRIO, NULL);
    if (ok != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "NetTask started (priority %d, stack %d)",
             NET_TASK_PRIO, NET_TASK_STACK);
    return ESP_OK;
}