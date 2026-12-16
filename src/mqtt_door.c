#include "mqtt_door.h"

#include <string.h>

#include "mqtt_client.h"
#include "esp_log.h"

#include "node_config.h"
#include "secrets.h"
#include "door_task.h"

static const char *TAG = "mqtt_door";

static esp_mqtt_client_handle_t s_client = NULL;
static volatile bool s_connected = false;

/* Accepts exactly "UNLOCK" or "LOCK" (trailing spaces/newlines are ignored). */
static bool parse_command(const char *data, int len, door_cmd_t *cmd)
{
    char buf[16];

    if (len <= 0 || len >= (int)sizeof(buf)) {
        return false;
    }
    memcpy(buf, data, (size_t)len);
    buf[len] = '\0';

    while (len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\r' ||
                       buf[len - 1] == '\n' || buf[len - 1] == '\t')) {
        buf[--len] = '\0';
    }

    if (strcmp(buf, "UNLOCK") == 0) {
        *cmd = DOOR_CMD_UNLOCK;
        return true;
    }
    if (strcmp(buf, "LOCK") == 0) {
        *cmd = DOOR_CMD_LOCK;
        return true;
    }
    return false;
}

/* Runs in the MQTT client task: keep it short, never block or delay here. */
static void handle_message(esp_mqtt_event_handle_t event)
{
    /* 1) topic must match exactly */
    if (event->topic_len != (int)strlen(MQTT_TOPIC_DOOR_CMD) ||
        memcmp(event->topic, MQTT_TOPIC_DOOR_CMD, (size_t)event->topic_len) != 0) {
        ESP_LOGW(TAG, "Ignored: unexpected topic '%.*s'",
                 event->topic_len > 64 ? 64 : event->topic_len, event->topic);
        return;
    }

    /* 2) payload must arrive in one piece */
    if (event->current_data_offset != 0 || event->data_len != event->total_data_len) {
        ESP_LOGW(TAG, "Ignored: payload fragmented or too large (%d bytes)",
                 event->total_data_len);
        return;
    }

    /* 3) payload must be a supported command */
    int shown = event->data_len > 32 ? 32 : event->data_len;
    door_cmd_t cmd;
    if (!parse_command(event->data, event->data_len, &cmd)) {
        ESP_LOGW(TAG, "Ignored: malformed or unsupported payload '%.*s'",
                 shown, event->data);
        return;
    }

    /* 4) hand over to DoorTask (non-blocking) */
    if (door_task_send(cmd)) {
        ESP_LOGI(TAG, "Valid command '%.*s' accepted", shown, event->data);
    } else {
        ESP_LOGW(TAG, "Ignored: DoorTask queue full");
    }
}

static void mqtt_event_handler(void *args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        s_connected = true;
        ESP_LOGI(TAG, "Connected to broker, subscribing to %s", MQTT_TOPIC_DOOR_CMD);
        /* Subscribing here means we re-subscribe after every reconnect. */
        esp_mqtt_client_subscribe(s_client, MQTT_TOPIC_DOOR_CMD, 1);
        break;

    case MQTT_EVENT_DISCONNECTED:
        s_connected = false;
        ESP_LOGW(TAG, "Disconnected from broker, will reconnect automatically");
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "Subscribed (msg_id %d)", event->msg_id);
        break;

    case MQTT_EVENT_DATA:
        handle_message(event);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGW(TAG, "MQTT error event");
        break;

    default:
        break;
    }
}

esp_err_t mqtt_door_start(void)
{
    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
        .credentials.client_id = "bca152-" NODE_ROOM,
        .session.keepalive = 15,
        .network.reconnect_timeout_ms = 3000,
    };

    s_client = esp_mqtt_client_init(&cfg);
    if (s_client == NULL) {
        return ESP_FAIL;
    }

    esp_err_t err = esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID,
                                                   mqtt_event_handler, NULL);
    if (err != ESP_OK) {
        return err;
    }

    ESP_LOGI(TAG, "Starting MQTT client");
    return esp_mqtt_client_start(s_client);
}

bool mqtt_door_is_connected(void)
{
    return s_connected;
}