#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Start SNTP (pool.ntp.org). Call after wifi_init(); it keeps retrying
 * in the background until Wi-Fi is up. */
esp_err_t time_sync_init(void);

/* Block (up to timeout_ms) until the clock has been set from NTP. */
bool time_sync_wait(uint32_t timeout_ms);

/* Current Unix time in seconds (UTC), or 0 if the clock is not synced yet.
 * 0 means "no reliable timestamp". */
int64_t time_sync_epoch(void);