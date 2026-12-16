#pragma once

#include <stdbool.h>
#include "esp_err.h"

/* Start the MQTT client. It connects to the broker, subscribes to
 * MQTT_TOPIC_DOOR_CMD, and forwards valid commands to DoorTask.
 * Reconnects and re-subscribes automatically. Call after wifi_init(). */
esp_err_t mqtt_door_start(void);

/* True while connected to the broker. */
bool mqtt_door_is_connected(void);