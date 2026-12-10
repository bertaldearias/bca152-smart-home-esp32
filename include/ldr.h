#pragma once

#include "esp_err.h"

/* Configure ADC1 for the LDR module analog output (PIN_LDR_ADC in node_config.h). */
esp_err_t ldr_init(void);

/* Read the LDR module.
 *   raw     : averaged ADC value, 0..4095 (12-bit)
 *   percent : relative light level, 0..100 %
 * This is a RELATIVE level, not calibrated lux. */
esp_err_t ldr_read(int *raw, int *percent);