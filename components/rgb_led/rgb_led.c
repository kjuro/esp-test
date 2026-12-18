#include "rgb_led.h"

#include "esp_err.h"
#include "esp_log.h"
#include "led_strip.h"

static const char *TAG = "rgb_led";
static led_strip_handle_t s_led_strip;

void configure_rgb_led(gpio_num_t gpio_num)
{
    ESP_LOGI(TAG, "Configured addressable LED");

    led_strip_config_t strip_config = {
        .strip_gpio_num = gpio_num,
        .max_leds = 1,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_RGB,
    };

    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000,
        .flags.with_dma = false,
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &s_led_strip));
    ESP_ERROR_CHECK(led_strip_clear(s_led_strip));
}

void set_rgb_led(uint8_t red, uint8_t green, uint8_t blue)
{
    ESP_ERROR_CHECK(led_strip_set_pixel(s_led_strip, 0, red, green, blue));
    ESP_ERROR_CHECK(led_strip_refresh(s_led_strip));
}
