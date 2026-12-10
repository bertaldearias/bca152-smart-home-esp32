#include "ldr.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#include "node_config.h"

/* GPIO34 = ADC1 channel 6 on the classic ESP32 */
#define LDR_ADC_UNIT      ADC_UNIT_1
#define LDR_ADC_CHANNEL   ADC_CHANNEL_6
#define LDR_ADC_MAX       4095
#define LDR_SAMPLES       8     /* average to reduce noise */

/* Many LDR modules output a HIGHER value when it is DARKER.
 * Set to 1 (e.g. in node_config.h) if your module is like that,
 * so that 100 % always means "bright". */
#ifndef LDR_INVERTED
#define LDR_INVERTED      0
#endif

static const char *TAG = "ldr";

static adc_oneshot_unit_handle_t s_adc = NULL;

esp_err_t ldr_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = LDR_ADC_UNIT,
    };
    esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &s_adc);
    if (err != ESP_OK) {
        return err;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,        /* full 0-3.3 V range */
        .bitwidth = ADC_BITWIDTH_12,
    };
    err = adc_oneshot_config_channel(s_adc, LDR_ADC_CHANNEL, &chan_cfg);
    if (err != ESP_OK) {
        return err;
    }

    ESP_LOGI(TAG, "LDR ready on GPIO%d (ADC1_CH6)", PIN_LDR_ADC);
    return ESP_OK;
}

esp_err_t ldr_read(int *raw, int *percent)
{
    if (s_adc == NULL || raw == NULL || percent == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    int sum = 0;
    for (int i = 0; i < LDR_SAMPLES; i++) {
        int v = 0;
        esp_err_t err = adc_oneshot_read(s_adc, LDR_ADC_CHANNEL, &v);
        if (err != ESP_OK) {
            return err;
        }
        sum += v;
    }

    int avg = sum / LDR_SAMPLES;
    int pct = (avg * 100) / LDR_ADC_MAX;
    if (LDR_INVERTED) {
        pct = 100 - pct;
    }

    *raw = avg;
    *percent = pct;
    return ESP_OK;
}