#include "servo.h"

#include "driver/ledc.h"
#include "esp_log.h"

#include "node_config.h"

/* Door positions (degrees). Change these if your servo moves the wrong way. */
#ifndef SERVO_LOCKED_ANGLE
#define SERVO_LOCKED_ANGLE    0
#endif
#ifndef SERVO_UNLOCKED_ANGLE
#define SERVO_UNLOCKED_ANGLE  90
#endif

/* Typical hobby servo (SG90): 0.5 ms .. 2.4 ms pulse every 20 ms */
#define SERVO_MIN_PULSE_US    500
#define SERVO_MAX_PULSE_US    2400
#define SERVO_PERIOD_US       20000

#define SERVO_LEDC_MODE       LEDC_LOW_SPEED_MODE
#define SERVO_LEDC_TIMER      LEDC_TIMER_0
#define SERVO_LEDC_CHANNEL    LEDC_CHANNEL_0
#define SERVO_LEDC_RES        LEDC_TIMER_14_BIT
#define SERVO_LEDC_FREQ_HZ    50
#define SERVO_DUTY_MAX        ((1 << 14) - 1)

static const char *TAG = "servo";

static bool s_ready = false;

esp_err_t servo_init(void)
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode = SERVO_LEDC_MODE,
        .timer_num = SERVO_LEDC_TIMER,
        .duty_resolution = SERVO_LEDC_RES,
        .freq_hz = SERVO_LEDC_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&timer_cfg);
    if (err != ESP_OK) {
        return err;
    }

    ledc_channel_config_t ch_cfg = {
        .gpio_num = PIN_SERVO,
        .speed_mode = SERVO_LEDC_MODE,
        .channel = SERVO_LEDC_CHANNEL,
        .timer_sel = SERVO_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    err = ledc_channel_config(&ch_cfg);
    if (err != ESP_OK) {
        return err;
    }

    s_ready = true;
    ESP_LOGI(TAG, "Servo ready on GPIO%d", PIN_SERVO);
    return servo_lock();   /* start in the locked / resting position */
}

esp_err_t servo_set_angle(int angle)
{
    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }

    if (angle < 0) {
        angle = 0;
    }
    if (angle > 180) {
        angle = 180;
    }

    uint32_t pulse_us = SERVO_MIN_PULSE_US +
        (uint32_t)angle * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) / 180;
    uint32_t duty = pulse_us * SERVO_DUTY_MAX / SERVO_PERIOD_US;

    esp_err_t err = ledc_set_duty(SERVO_LEDC_MODE, SERVO_LEDC_CHANNEL, duty);
    if (err != ESP_OK) {
        return err;
    }
    return ledc_update_duty(SERVO_LEDC_MODE, SERVO_LEDC_CHANNEL);
}

esp_err_t servo_lock(void)
{
    ESP_LOGI(TAG, "LOCKED (%d deg)", SERVO_LOCKED_ANGLE);
    return servo_set_angle(SERVO_LOCKED_ANGLE);
}

esp_err_t servo_unlock(void)
{
    ESP_LOGI(TAG, "UNLOCKED (%d deg)", SERVO_UNLOCKED_ANGLE);
    return servo_set_angle(SERVO_UNLOCKED_ANGLE);
}