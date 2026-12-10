#pragma once

#include "esp_err.h"

/* Configure LEDC PWM (50 Hz) on PIN_SERVO and move to the locked position. */
esp_err_t servo_init(void);

/* Move to an angle, 0..180 degrees (clamped). */
esp_err_t servo_set_angle(int angle);

/* Door-lock helpers (angles are defined in servo.c). */
esp_err_t servo_lock(void);
esp_err_t servo_unlock(void);