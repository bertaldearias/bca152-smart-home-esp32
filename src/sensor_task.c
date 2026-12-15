#include "sensor_task.h"

#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "node_config.h"
#include "sensor_data.h"
#include "dht11.h"
#include "pir.h"
#include "ldr.h"
#include "time_sync.h"

#define SENSOR_TASK_STACK  4096
#define SENSOR_TASK_PRIO   2

static const char *TAG = "sensor_task";

static QueueHandle_t s_queue = NULL;

static void sensor_task(void *arg)
{
    /* vTaskDelayUntil() keeps a fixed period: the next wake-up is computed
     * from last_wake, so the time spent reading sensors does not accumulate
     * as drift (unlike vTaskDelay). */
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        sensor_data_t s = {0};
        s.epoch_s = time_sync_epoch();
        s.uptime_ms = (uint32_t)(esp_timer_get_time() / 1000);

        /* DHT11 */
        dht11_data_t d;
        esp_err_t err = dht11_read(&d);
        if (err == ESP_OK) {
            s.dht_valid = true;
            s.temperature = d.temperature;
            s.humidity = d.humidity;
        } else {
            s.dht_valid = false;   /* rejected read: never reported as valid */
            ESP_LOGW(TAG, "[%s] DHT11 read rejected: %s",
                     NODE_ROOM, esp_err_to_name(err));
        }

        /* PIR */
        s.motion = pir_motion_detected();

        /* LDR */
        esp_err_t ldr_err = ldr_read(&s.light_raw, &s.light_pct);
        if (ldr_err == ESP_OK) {
            s.light_valid = true;
        } else {
            s.light_valid = false;
            ESP_LOGW(TAG, "[%s] LDR read failed: %s",
                     NODE_ROOM, esp_err_to_name(ldr_err));
        }

        /* Never block here: if the consumer is slow, drop the sample
         * instead of delaying the next measurement. */
        if (xQueueSend(s_queue, &s, 0) != pdTRUE) {
            ESP_LOGW(TAG, "[%s] Queue full, sample dropped", NODE_ROOM);
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

esp_err_t sensor_task_start(QueueHandle_t out_queue)
{
    if (out_queue == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    s_queue = out_queue;

    BaseType_t ok = xTaskCreate(sensor_task, "SensorTask",
                                SENSOR_TASK_STACK, NULL,
                                SENSOR_TASK_PRIO, NULL);
    if (ok != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "SensorTask started (period %d ms, priority %d)",
             SENSOR_PERIOD_MS, SENSOR_TASK_PRIO);
    return ESP_OK;
}