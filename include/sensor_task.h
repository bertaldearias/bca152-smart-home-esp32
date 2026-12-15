#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/* Create SensorTask. It periodically reads the sensors and sends one
 * sensor_data_t per period into out_queue.
 * The sensors (dht11_init, pir_init, ldr_init) must be initialized first. */
esp_err_t sensor_task_start(QueueHandle_t out_queue);