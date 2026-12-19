#include "driver/gpio.h"
#include "esp_log.h"
#include "button.h"
#include "rgb_led.h"
#include "led.h"
#include "matrix.h"
#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "test";

#define RGB_LED_GPIO GPIO_NUM_8
#define BUTTON_GPIO GPIO_NUM_22
#define LED_GPIO GPIO_NUM_5
#define DHT11_GPIO GPIO_NUM_4
#define MATRIX_DIN_GPIO GPIO_NUM_21
#define MATRIX_CS_GPIO GPIO_NUM_20
#define MATRIX_CLK_GPIO GPIO_NUM_19
#define MATRIX_INTENSITY 5

#define log ESP_LOGI

static size_t s_color_index = 0;
static const char *const s_color_names[] = {"black", "red", "green", "blue"};
static const uint8_t s_letter_a[8] = {
    0x18,
    0x3C,
    0x66,
    0x66,
    0x7E,
    0x66,
    0x66,
    0x66,
};
static const uint8_t s_letter_b[8] = {
    0x7C,
    0x66,
    0x66,
    0x7C,
    0x66,
    0x66,
    0x66,
    0x7C,
};
static const uint8_t s_letter_c[8] = {
    0x3C,
    0x66,
    0x60,
    0x60,
    0x60,
    0x60,
    0x66,
    0x3C,
};
static const uint8_t *const s_matrix_letters[] = {
    s_letter_a,
    s_letter_b,
    s_letter_c,
};
static size_t s_matrix_index = 0;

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
    ESP_ERROR_CHECK(matrix_init(MATRIX_DIN_GPIO, MATRIX_CLK_GPIO, MATRIX_CS_GPIO));
    ESP_ERROR_CHECK(matrix_intensity(MATRIX_INTENSITY));

    led_new(LED_GPIO, &led);
    configure_rgb_led(RGB_LED_GPIO);
    configure_button(BUTTON_GPIO, button_click_cb, button_double_click_cb);

    while (1) {
        dht11_log(DHT11_GPIO);
        if (s_matrix_index < sizeof(s_matrix_letters) / sizeof(s_matrix_letters[0])) {
            ESP_ERROR_CHECK(matrix_show(s_matrix_letters[s_matrix_index], 3));
        } else {
            ESP_ERROR_CHECK(matrix_clear());
        }
        s_matrix_index = (s_matrix_index + 1) %
                         (sizeof(s_matrix_letters) / sizeof(s_matrix_letters[0]) + 1);
        led_toggle(led);
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
