#pragma once

#include "esp_err.h"
#include "sensor_data.h"

/* Send one sample to InfluxDB (HTTP POST, line protocol, precision = seconds).
 *   rssi : Wi-Fi signal strength in dBm (0 = unknown, field is omitted)
 * Returns ESP_OK only when InfluxDB answers 204 No Content.
 * Samples without a valid timestamp (epoch_s == 0) are refused. */
esp_err_t influx_write_sample(const sensor_data_t *s, int rssi);