#pragma once

#include "driver/gpio.h"
#include "esp_err.h"

/**
 * @brief Read temperature and humidity from a DHT11 sensor.
 *
 * Blocks for ~45 ms and disables interrupts during the bit-banged transfer.
 * The sensor needs at least 1 s between reads.
 *
 * @param gpio_num    GPIO the sensor data line is connected to
 * @param temperature Temperature in degrees Celsius
 * @param humidity    Relative humidity in percent
 * @return ESP_OK, ESP_ERR_TIMEOUT (no/garbled response) or ESP_ERR_INVALID_CRC
 */
esp_err_t dht11_read(gpio_num_t gpio_num, float *temperature, float *humidity);

/**
 * @brief Read the sensor and log temperature and humidity (warning on failure).
 *
 * @return result of dht11_read()
 */
esp_err_t dht11_log(gpio_num_t gpio_num);
