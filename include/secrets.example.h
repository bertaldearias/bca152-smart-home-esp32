#pragma once

/* Copy this file to include/secrets.h and fill in your real values.
 * secrets.h is listed in .gitignore and must NEVER be committed. */

/* Wi-Fi (2.4 GHz only; e.g. a phone or laptop hotspot) */
#define WIFI_SSID        "YOUR_WIFI_NAME"
#define WIFI_PASSWORD    "YOUR_WIFI_PASSWORD"

/* InfluxDB (local instance, LAN only) */
#define INFLUX_HOST      "192.168.137.1"      /* IPv4 of the PC running InfluxDB */
#define INFLUX_PORT      8086
#define INFLUX_ORG       "your-org"
#define INFLUX_BUCKET    "your-bucket"
#define INFLUX_TOKEN     "YOUR_WRITE_ONLY_TOKEN"

/* MQTT broker (e.g. Mosquitto on the same PC) */
#define MQTT_BROKER_URI  "mqtt://192.168.137.1:1883"
#define MQTT_USERNAME    "YOUR_MQTT_USERNAME"
#define MQTT_PASSWORD    "YOUR_MQTT_PASSWORD"