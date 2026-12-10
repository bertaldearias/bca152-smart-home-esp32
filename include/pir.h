#pragma once

#include <stdbool.h>
#include "esp_err.h"

/* Configure the PIR output pin (PIN_PIR in node_config.h) as input. */
esp_err_t pir_init(void);

/* Returns true if the PIR output is HIGH (motion detected). */
bool pir_motion_detected(void);