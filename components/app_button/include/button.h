#pragma once

#include "driver/gpio.h"

typedef void (*button_event_callback_t)(void *arg, void *usr_data);

void configure_button(gpio_num_t gpio_num, button_event_callback_t click_callback, button_event_callback_t double_click_callback);

