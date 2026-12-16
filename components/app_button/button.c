#include <stdio.h>
#include "button.h"
#include "esp_err.h"
#include "button_gpio.h"
#include "iot_button.h"

#define BUTTON_ACTIVE_LEVEL 0

void configure_button(gpio_num_t gpio_num, button_event_callback_t click_callback,
                      button_event_callback_t double_click_callback)
{
    const button_config_t btn_cfg = {0};
    const button_gpio_config_t btn_gpio_cfg = {
        .gpio_num = gpio_num,
        .active_level = BUTTON_ACTIVE_LEVEL,
    };

    button_handle_t gpio_btn = NULL;
    ESP_ERROR_CHECK(iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &gpio_btn));
    ESP_ERROR_CHECK(iot_button_register_cb(gpio_btn, BUTTON_SINGLE_CLICK, NULL, click_callback, NULL));
    ESP_ERROR_CHECK(iot_button_register_cb(gpio_btn, BUTTON_DOUBLE_CLICK, NULL, double_click_callback, NULL));
}
