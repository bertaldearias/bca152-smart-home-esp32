#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Initialize NVS, network stack and Wi-Fi station mode, then start connecting.
 * Reconnects automatically if the connection drops. Returns immediately. */
esp_err_t wifi_init(void);

/* Block (up to timeout_ms) until Wi-Fi has an IP address. */
bool wifi_wait_connected(uint32_t timeout_ms);

/* True if currently connected with an IP address. */
bool wifi_is_connected(void);

/* Signal strength in dBm, or 0 if not connected. */
int wifi_get_rssi(void);