#pragma once

#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

esp_err_t matrix_init(gpio_num_t din_gpio, gpio_num_t clk_gpio, gpio_num_t cs_gpio);
/* Matrix orientation: 0=top (default), 1=right, 2=bottom, 3=left. */
esp_err_t matrix_show(const uint8_t rows[8], uint8_t rotate);
esp_err_t matrix_clear(void);
/* Sets the MAX7219 intensity from 0 (minimum) to 15 (maximum). */
esp_err_t matrix_intensity(uint8_t intensity);
