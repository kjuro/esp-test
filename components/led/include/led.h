#pragma once

#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"

typedef struct led_t *led_handle_t;

/**
 * @brief Create an LED on a GPIO, driven by LEDC PWM. The LED starts off.
 *
 * Each LED uses one LEDC channel; creation fails with ESP_ERR_NOT_FOUND
 * when all channels are taken.
 */
esp_err_t led_new(gpio_num_t gpio_num, led_handle_t *out_led);

/** @brief Release the LEDC channel and GPIO; the LED is turned off. */
esp_err_t led_delete(led_handle_t led);

/** @brief Turn the LED on at full intensity. */
esp_err_t led_on(led_handle_t led);

/** @brief Turn the LED off. */
esp_err_t led_off(led_handle_t led);

/** @brief Turn the LED off if it is lit, otherwise on at its last non-zero intensity. */
esp_err_t led_toggle(led_handle_t led);

/** @brief Set LED intensity (PWM duty) in percent, 0-100. */
esp_err_t led_set_intensity(led_handle_t led, uint8_t percent);
