#pragma once

#include <stdint.h>

#include "driver/gpio.h"

void configure_rgb_led(gpio_num_t gpio_num);
void set_rgb_led(uint8_t red, uint8_t green, uint8_t blue);
