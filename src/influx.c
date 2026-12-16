#include "influx.h"

#include <stdarg.h>
#include <stdio.h>

#include "esp_http_client.h"
#include "esp_log.h"

#include "node_config.h"
#include "secrets.h"

#define INFLUX_MEASUREMENT  "room_env"
#define LINE_BUF_SIZE       256
#define HTTP_TIMEOUT_MS     5000

static const char *TAG = "influx";

/* Append formatted text to buf at *pos (never writes past len). */
static void append(char *buf, size_t len, int *pos, const char *fmt, ...)
{
    if (*pos < 0 || (size_t)*pos >= len) {
        return;
    }
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf + *pos, len - (size_t)*pos, fmt, args);
    va_end(args);
    if (n > 0) {
        *pos += n;
    }
}

/* Build one line:  room_env,room=kitchen temperature=25.0,... 1765000000 */
static int build_line(const sensor_data_t *s, int rssi, char *buf, size_t len)
{
    int pos = 0;
    const char *sep = "";

    append(buf, len, &pos, "%s,room=%s ", INFLUX_MEASUREMENT, NODE_ROOM);

    if (s->dht_valid) {   /* rejected DHT reads are never sent as valid data */
        append(buf, len, &pos, "%stemperature=%.1f,humidity=%.1f",
               sep, s->temperature, s->humidity);
        sep = ",";
    }

    append(buf, len, &pos, "%smotion=%di", sep, s->motion ? 1 : 0);
    sep = ",";

    if (s->light_valid) {
        append(buf, len, &pos, ",light_pct=%di,light_raw=%di",
               s->light_pct, s->light_raw);
    }

    if (rssi != 0) {
        append(buf, len, &pos, ",rssi=%di", rssi);
    }

    append(buf, len, &pos, " %lld", (long long)s->epoch_s);
    return pos;
}

esp_err_t influx_write_sample(const sensor_data_t *s, int rssi)
{
    if (s == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s->epoch_s == 0) {
        ESP_LOGW(TAG, "[%s] No valid timestamp yet, sample not sent", NODE_ROOM);
        return ESP_ERR_INVALID_STATE;
    }

    char line[LINE_BUF_SIZE];
    int len = build_line(s, rssi, line, sizeof(line));
    if (len <= 0 || len >= (int)sizeof(line)) {
        ESP_LOGE(TAG, "Line protocol buffer too small");
        return ESP_ERR_NO_MEM;
    }

    char query[128];
    snprintf(query, sizeof(query), "org=%s&bucket=%s&precision=s",
             INFLUX_ORG, INFLUX_BUCKET);

    esp_http_client_config_t cfg = {
        .host = INFLUX_HOST,
        .port = INFLUX_PORT,
        .path = "/api/v2/write",
        .query = query,
        .transport_type = HTTP_TRANSPORT_OVER_TCP,
        .method = HTTP_METHOD_POST,
        .timeout_ms = HTTP_TIMEOUT_MS,
    };

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (client == NULL) {
        return ESP_FAIL;
    }

    char auth[192];
    snprintf(auth, sizeof(auth), "Token %s", INFLUX_TOKEN);
    esp_http_client_set_header(client, "Authorization", auth);
    esp_http_client_set_header(client, "Content-Type", "text/plain; charset=utf-8");
    esp_http_client_set_post_field(client, line, len);

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status == 204) {
            ESP_LOGI(TAG, "[%s] Sent: %s", NODE_ROOM, line);
        } else {
            ESP_LOGW(TAG, "[%s] InfluxDB replied HTTP %d", NODE_ROOM, status);
            err = ESP_FAIL;
        }
    } else {
        ESP_LOGW(TAG, "[%s] HTTP request failed: %s",
                 NODE_ROOM, esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}