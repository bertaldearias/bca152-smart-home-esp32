#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/* Create NetTask. It blocks on in_queue, and sends every sample to
 * InfluxDB. Wi-Fi and time sync should already be started. */
esp_err_t net_task_start(QueueHandle_t in_queue);