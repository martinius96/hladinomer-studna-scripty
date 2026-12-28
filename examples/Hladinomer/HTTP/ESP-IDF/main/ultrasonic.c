/**
 * @file ultrasonic.c
 *
 * ESP-IDF driver for ultrasonic range meters, e.g. HC-SR04, HY-SRF05 and so on
 *
 * Ported from esp-open-rtos
 * Copyright (C) 2016, 2018 Ruslan V. Uss <unclerus@gmail.com>
 * BSD Licensed as described in the file LICENSE
 */
 
#include "ultrasonic.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>
#include <esp_rom_sys.h>

#define TRIGGER_LOW_DELAY 4
#define TRIGGER_HIGH_DELAY 10
#define PING_TIMEOUT_US 25000
#define ROUNDTRIP_US_PER_CM 58

static inline int64_t get_time_us(void)
{
    return esp_timer_get_time();
}

static inline bool timeout_expired(int64_t start, int64_t len_us)
{
    return (get_time_us() - start) >= len_us;
}

void ultrasonic_init(const ultrasonic_sensor_t *dev)
{
    if (!dev)
        return;

    gpio_set_direction(dev->trigger_pin, GPIO_MODE_OUTPUT);
    gpio_set_direction(dev->echo_pin, GPIO_MODE_INPUT);
    gpio_set_level(dev->trigger_pin, 0);
}

esp_err_t ultrasonic_measure_cm(const ultrasonic_sensor_t *dev, uint32_t max_distance, uint32_t *distance)
{
    if (!dev || !distance)
        return ESP_ERR_INVALID_ARG;

    int64_t busy_start = get_time_us();
    while (gpio_get_level(dev->echo_pin))
    {
        if (timeout_expired(busy_start, PING_TIMEOUT_US))
            return ESP_ERR_ULTRASONIC_PING;
    }

    // SEND TRIGGER SIGNAL
    gpio_set_level(dev->trigger_pin, 0);
    esp_rom_delay_us(TRIGGER_LOW_DELAY);
    gpio_set_level(dev->trigger_pin, 1);
    esp_rom_delay_us(TRIGGER_HIGH_DELAY);
    gpio_set_level(dev->trigger_pin, 0);

    // Èakanie na nábehovú hranu ECHO
    int64_t start = get_time_us();
    while (!gpio_get_level(dev->echo_pin))
    {
        if (timeout_expired(start, PING_TIMEOUT_US))
            return ESP_ERR_ULTRASONIC_PING_TIMEOUT;
    }

    // RECEIVED PULSE CALCULATION
    int64_t echo_start = get_time_us();
    int64_t meas_timeout_us = (int64_t)max_distance * ROUNDTRIP_US_PER_CM;
    int64_t echo_end = echo_start;

    while (gpio_get_level(dev->echo_pin))
    {
        echo_end = get_time_us();
        if (timeout_expired(echo_start, meas_timeout_us))
            return ESP_ERR_ULTRASONIC_ECHO_TIMEOUT;
    }

    *distance = (uint32_t)((echo_end - echo_start) / ROUNDTRIP_US_PER_CM);
    return ESP_OK;
}
