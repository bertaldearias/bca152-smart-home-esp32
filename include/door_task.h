#pragma once

#include <stdbool.h>
#include "esp_err.h"

typedef enum {
    DOOR_CMD_UNLOCK,
    DOOR_CMD_LOCK,
} door_cmd_t;

/* Create DoorTask (owns the servo). Call servo_init() first. */
esp_err_t door_task_start(void);

/* Queue a command for DoorTask. Never blocks, so it is safe to call
 * from the MQTT event handler. Returns false if the queue is full. */
bool door_task_send(door_cmd_t cmd);