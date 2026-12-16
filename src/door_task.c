#include "door_task.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "node_config.h"
#include "servo.h"

#define DOOR_TASK_STACK   3072
#define DOOR_TASK_PRIO    3     /* mostly Blocked; reacts quickly to a command */
#define DOOR_QUEUE_LEN    4

static const char *TAG = "door_task";

static QueueHandle_t s_queue = NULL;

static void door_task(void *arg)
{
    bool unlocked = false;

    for (;;) {
        /* Locked: sleep until a command arrives (no CPU used).
         * Unlocked: wait for a command, but only for DOOR_UNLOCK_MS.
         * If the wait times out, the door locks again by itself. */
        TickType_t wait = unlocked ? pdMS_TO_TICKS(DOOR_UNLOCK_MS) : portMAX_DELAY;
        door_cmd_t cmd;

        if (xQueueReceive(s_queue, &cmd, wait) == pdTRUE) {
            if (cmd == DOOR_CMD_UNLOCK) {
                ESP_LOGI(TAG, "UNLOCK command: unlocking for %d ms", DOOR_UNLOCK_MS);
                servo_unlock();
                unlocked = true;   /* a new UNLOCK while unlocked restarts the timer */
            } else {
                ESP_LOGI(TAG, "LOCK command: locking now");
                servo_lock();
                unlocked = false;
            }
        } else {
            ESP_LOGI(TAG, "Unlock time elapsed: locking automatically");
            servo_lock();
            unlocked = false;
        }
    }
}

esp_err_t door_task_start(void)
{
    s_queue = xQueueCreate(DOOR_QUEUE_LEN, sizeof(door_cmd_t));
    if (s_queue == NULL) {
        return ESP_ERR_NO_MEM;
    }

    BaseType_t ok = xTaskCreate(door_task, "DoorTask",
                                DOOR_TASK_STACK, NULL,
                                DOOR_TASK_PRIO, NULL);
    if (ok != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "DoorTask started (priority %d, stack %d)",
             DOOR_TASK_PRIO, DOOR_TASK_STACK);
    return ESP_OK;
}

bool door_task_send(door_cmd_t cmd)
{
    if (s_queue == NULL) {
        return false;
    }
    return xQueueSend(s_queue, &cmd, 0) == pdTRUE;
}