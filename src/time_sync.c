#include "time_sync.h"

#include <stdlib.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_sntp.h"

static const char *TAG = "time_sync";

/* Any time before this (Nov 2023) means the clock was never set. */
#define MIN_VALID_EPOCH  1700000000LL

esp_err_t time_sync_init(void)
{
    /* Local time zone for logs (Philippines, UTC+8).
     * The Unix epoch used for database timestamps is always UTC. */
    setenv("TZ", "PST-8", 1);
    tzset();

    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "pool.ntp.org");
    esp_sntp_setservername(1, "time.google.com");
    esp_sntp_init();

    ESP_LOGI(TAG, "SNTP started");
    return ESP_OK;
}

bool time_sync_wait(uint32_t timeout_ms)
{
    TickType_t start = xTaskGetTickCount();
    while (time_sync_epoch() == 0) {
        if ((xTaskGetTickCount() - start) > pdMS_TO_TICKS(timeout_ms)) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
    return true;
}

int64_t time_sync_epoch(void)
{
    time_t now = 0;
    time(&now);
    if ((int64_t)now < MIN_VALID_EPOCH) {
        return 0;
    }
    return (int64_t)now;
}