#include "driver/gpio.h"
#include "esp_log.h"
#include "led_strip.h"
#include "button.h"

static const char *TAG = "test";

#define RGB_LED_GPIO GPIO_NUM_8
#define BUTTON_GPIO GPIO_NUM_22

static size_t s_color_index = 0;
static const char *const s_color_names[] = {"black", "red", "green", "blue"};

static led_strip_handle_t led_strip;
static const uint8_t s_led_colors[][3] = {
    {0, 0, 0},
    {255, 0, 0},
    {0, 255, 0},
    {0, 0, 255},
};

static void update_led(void)
{
    ESP_ERROR_CHECK(led_strip_set_pixel(led_strip, 0,
                                        s_led_colors[s_color_index][0],
                                        s_led_colors[s_color_index][1],
                                        s_led_colors[s_color_index][2]));
    ESP_ERROR_CHECK(led_strip_refresh(led_strip));
}

static void configure_led(void)
{
    ESP_LOGI(TAG, "Configured addressable LED");
    /* LED strip initialization with the GPIO and pixels number*/
    led_strip_config_t strip_config = {
        .strip_gpio_num = RGB_LED_GPIO,
        .max_leds = 1, // at least one LED on board
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_RGB,
    };

    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags.with_dma = false,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));

    /* Set all LED off to clear all pixels */
    ESP_ERROR_CHECK(led_strip_clear(led_strip));
}

static void button_click_cb(void *arg, void *usr_data)
{
    s_color_index = (s_color_index + 1) % (sizeof(s_color_names) / sizeof(s_color_names[0]));
    update_led();
    ESP_LOGI(TAG, "LED color: %s", s_color_names[s_color_index]);
}

static void button_double_click_cb(void *arg, void *usr_data)
{
    ESP_LOGI(TAG, "BUTTON_DOUBLE_CLICK");
}

void app_main(void)
{

    configure_led();

    configure_button(BUTTON_GPIO, button_click_cb, button_double_click_cb);

}
