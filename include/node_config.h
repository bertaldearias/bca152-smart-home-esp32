#pragma once

/* ============================================================
 * node_config.h
 * Per-node configuration for the Smart Home ESP32 project.
 * Change ONLY the "PER-BOARD SETTINGS" section before flashing
 * each board.
 * ============================================================ */

/* ---------------- PER-BOARD SETTINGS ---------------- */

/* Room / device identifier (must be unique per board):
 *   "kitchen", "bathroom", "bedroom", "livingroom" */
#define NODE_ROOM        "livingroom"

/* 1 only for the living-room board (servo / door lock), else 0 */
#define NODE_HAS_SERVO   1

/* Sensor model used for temperature/humidity:
 *   1 = DHT11, 2 = DHT22 */
#define NODE_DHT_MODEL   1

/* ---------------- PIN ALLOCATION (same on all boards) ---------------- */

#define PIN_DHT          4    /* DHT data (needs pull-up if bare sensor) */
#define PIN_PIR          27   /* PIR OUT (3.3V logic) */
#define PIN_LDR_ADC      34   /* LDR AO -> ADC1_CH6 (Wi-Fi safe) */
#define PIN_SERVO        18   /* Servo PWM signal (living room only) */

/* ---------------- TIMING ---------------- */

#define SENSOR_PERIOD_MS 2000 /* DHT11 needs >= 1-2 s between reads */