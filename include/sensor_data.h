#pragma once

#include <stdbool.h>
#include <stdint.h>

/* One complete sensor sample passed from SensorTask to its consumers. */
typedef struct {
    int64_t  epoch_s;       /* Unix time (UTC) in seconds, 0 = clock not synced yet */
    uint32_t uptime_ms;     /* time since boot */

    bool  dht_valid;        /* false = rejected read, temperature/humidity are NOT valid */
    float temperature;      /* degrees C */
    float humidity;         /* % RH */

    bool  motion;           /* true = motion detected */

    bool  light_valid;      /* false = ADC read failed */
    int   light_raw;        /* 0..4095 */
    int   light_pct;        /* relative light level, 0..100 % */
} sensor_data_t;