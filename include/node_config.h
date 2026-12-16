#pragma once

#include "sdkconfig.h"

/* ============================================================
 * node_config.h
 * Per-node configuration for the Smart Home ESP32 project.
 * The room is selected by the PlatformIO environment
 * (see platformio.ini): kitchen, bathroom, bedroom, livingroom.
 * The pins depend on the chip (classic ESP32 or ESP32-S3).
 * ============================================================ */

/* ---------------- ROOM SELECTION (from platformio.ini) ---------------- */

#if defined(ROOM_KITCHEN)
    #define NODE_ROOM        "kitchen"
    #define NODE_HAS_SERVO   0
#elif defined(ROOM_BATHROOM)
    #define NODE_ROOM        "bathroom"
    #define NODE_HAS_SERVO   0
#elif defined(ROOM_BEDROOM)
    #define NODE_ROOM        "bedroom"
    #define NODE_HAS_SERVO   0
#elif defined(ROOM_LIVINGROOM)
    #define NODE_ROOM        "livingroom"
    #define NODE_HAS_SERVO   1
#else
    #error "No room selected. Build with -e kitchen / bathroom / bedroom / livingroom"
#endif

/* Sensor model used for temperature/humidity:
 *   1 = DHT11, 2 = DHT22 */
#define NODE_DHT_MODEL   1

/* ---------------- PIN ALLOCATION ---------------- */

#if CONFIG_IDF_TARGET_ESP32S3
    /* ESP32-S3: GPIO27 and GPIO34 do not exist on this chip.
     * GPIO7 = ADC1 channel 6, the same channel as GPIO34 on the classic ESP32,
     * so ldr.c stays unchanged. */
    #define PIN_DHT          4    /* DHT data (needs pull-up if bare sensor) */
    #define PIN_PIR          5    /* PIR OUT (3.3V logic) */
    #define PIN_LDR_ADC      7    /* LDR AO -> ADC1_CH6 (Wi-Fi safe) */
    #define PIN_SERVO        18   /* Servo PWM signal (living room only) */
#else
    /* Classic ESP32 */
    #define PIN_DHT          4    /* DHT data (needs pull-up if bare sensor) */
    #define PIN_PIR          27   /* PIR OUT (3.3V logic) */
    #define PIN_LDR_ADC      34   /* LDR AO -> ADC1_CH6 (Wi-Fi safe) */
    #define PIN_SERVO        18   /* Servo PWM signal (living room only) */
#endif

/* ---------------- TIMING ---------------- */

#define SENSOR_PERIOD_MS 2000 /* DHT11 needs >= 1-2 s between reads */

/* ---------------- DOOR CONTROL (living room) ---------------- */

/* Project-specific MQTT topic. Payloads: "UNLOCK" or "LOCK". */
#define MQTT_TOPIC_DOOR_CMD  "bca152/p3/smarthome/livingroom/door/cmd"

/* How long the door stays unlocked before it locks again automatically */
#define DOOR_UNLOCK_MS       5000