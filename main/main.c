#include "driver/gpio.h"
#include "esp_log.h"
#include "led_strip.h"
#include "sdkconfig.h"
#include "iot_button.h"
#include "button_gpio.h"

static const char *TAG = "example";

/* Use project configuration menu (idf.py menuconfig) to choose the GPIO to blink,
   or you can edit the following line and set a number here.
*/
#define BLINK_GPIO CONFIG_BLINK_GPIO

#define BUTTON_GPIO GPIO_NUM_22
#define BUTTON_ACTIVE_LEVEL 0

#define CONFIG_BLINK_GPIO GPIO_NUM_8
#define CONFIG_BLINK_LED_STRIP 1
#define CONFIG_BLINK_LED_STRIP_BACKEND_RMT 1

static size_t s_color_index = 0;
static const char *const s_color_names[] = {"black", "red", "green", "blue"};

#ifdef CONFIG_BLINK_LED_STRIP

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
        .strip_gpio_num = BLINK_GPIO,
        .max_leds = 1, // at least one LED on board
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_RGB,
    };
#if CONFIG_BLINK_LED_STRIP_BACKEND_RMT
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags.with_dma = false,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
#elif CONFIG_BLINK_LED_STRIP_BACKEND_SPI
    led_strip_spi_config_t spi_config = {
        .spi_bus = SPI2_HOST,
        .flags.with_dma = true,
    };
    ESP_ERROR_CHECK(led_strip_new_spi_device(&strip_config, &spi_config, &led_strip));
#else
#error "unsupported LED strip backend"
#endif
    /* Set all LED off to clear all pixels */
    ESP_ERROR_CHECK(led_strip_clear(led_strip));
}

#elif CONFIG_BLINK_LED_GPIO

static void update_led(void)
{
    ESP_ERROR_CHECK(gpio_set_level(BLINK_GPIO, s_color_index != 0));
}

static void configure_led(void)
{
    ESP_LOGI(TAG, "Configured single-color GPIO LED");
    ESP_ERROR_CHECK(gpio_reset_pin(BLINK_GPIO));
    /* Set the GPIO as a push/pull output */
    ESP_ERROR_CHECK(gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT));
    update_led();
}

#else
#error "unsupported LED type"
#endif

static void button_press_down_cb(void *arg, void *usr_data)
{
    s_color_index = (s_color_index + 1) % (sizeof(s_color_names) / sizeof(s_color_names[0]));
    update_led();
    ESP_LOGI(TAG, "LED color: %s", s_color_names[s_color_index]);
}

// Double-click callback function
static void button_double_click_cb(void *arg, void *usr_data)
{
    ESP_LOGI(TAG, "BUTTON_DOUBLE_CLICK");
}

static void configure_button(void)
{
    // Define button configuration
    const button_config_t btn_cfg = {0};
    const button_gpio_config_t btn_gpio_cfg = {
        .gpio_num = BUTTON_GPIO,             // GPIO number the button is connected to
        .active_level = BUTTON_ACTIVE_LEVEL, // Active level (0 for active low, 1 for active high)
    };

    // Create button handle
    button_handle_t gpio_btn = NULL;
    ESP_ERROR_CHECK(iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &gpio_btn));

    ESP_ERROR_CHECK(iot_button_register_cb(gpio_btn, BUTTON_PRESS_DOWN, NULL, button_press_down_cb, NULL));

    // Register double-click event
    ESP_ERROR_CHECK(iot_button_register_cb(gpio_btn, BUTTON_DOUBLE_CLICK, NULL, button_double_click_cb, NULL));
}

void app_main(void)
{

    /* Configure the peripheral according to the LED type */
    configure_led();

    configure_button();

}
