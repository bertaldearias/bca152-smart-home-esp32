#pragma once

#include "esp_err.h"

typedef struct {
    float temperature;  /* degrees C */
    float humidity;     /* % RH */
} dht11_data_t;

/* Configure the DHT11 data pin (PIN_DHT in node_config.h). */
esp_err_t dht11_init(void);

/* Read one sample. Returns ESP_OK only if the checksum is valid.
 * On any error the output must NOT be treated as a valid measurement. */
esp_err_t dht11_read(dht11_data_t *out);