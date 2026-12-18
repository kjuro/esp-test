#include "driver/gpio.h"
#include "esp_log.h"
#include "button.h"
#include "rgb_led.h"
#include "led.h"
#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "test";

#define RGB_LED_GPIO GPIO_NUM_8
#define BUTTON_GPIO GPIO_NUM_22
#define LED_GPIO GPIO_NUM_5
#define DHT11_GPIO GPIO_NUM_4

#define log ESP_LOGI

static size_t s_color_index = 0;
static const char *const s_color_names[] = {"black", "red", "green", "blue"};

led_handle_t led;

static const uint8_t s_led_colors[][3] = {
    {0, 0, 0},
    {255, 0, 0},
    {0, 255, 0},
    {0, 0, 255},
};

static void update_led(void)
{
    set_rgb_led(s_led_colors[s_color_index][0],
                s_led_colors[s_color_index][1],
                s_led_colors[s_color_index][2]);
}

static void button_click_cb(void *arg, void *usr_data)
{
    s_color_index = (s_color_index + 1) % (sizeof(s_color_names) / sizeof(s_color_names[0]));
    update_led();
    log(TAG, "LED color: %s", s_color_names[s_color_index]);
}

static void button_double_click_cb(void *arg, void *usr_data)
{
    led_toggle(led);
    log(TAG, "BUTTON_DOUBLE_CLICK");
}

void app_main(void)
{
    
    led_new(LED_GPIO, &led);
    configure_rgb_led(RGB_LED_GPIO);
    configure_button(BUTTON_GPIO, button_click_cb, button_double_click_cb);

    while (1) {
        dht11_log(DHT11_GPIO);
        led_toggle(led);
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
