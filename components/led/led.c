#include "led.h"

#include <stdbool.h>
#include <stdlib.h>
#include "driver/ledc.h"

#define LED_TIMER LEDC_TIMER_0
#define LED_SPEED_MODE LEDC_LOW_SPEED_MODE
#define LED_DUTY_RESOLUTION LEDC_TIMER_10_BIT
#define LED_MAX_DUTY ((1U << LED_DUTY_RESOLUTION) - 1)
#define LED_FREQUENCY_HZ 5000

struct led_t {
    ledc_channel_t channel;
    uint8_t intensity;      // current intensity in percent
    uint8_t last_intensity; // last non-zero intensity, restored by led_toggle
};

static bool s_timer_configured = false;
static uint32_t s_used_channels = 0;

static esp_err_t configure_timer(void)
{
    if (s_timer_configured) {
        return ESP_OK;
    }
    const ledc_timer_config_t timer_cfg = {
        .speed_mode = LED_SPEED_MODE,
        .duty_resolution = LED_DUTY_RESOLUTION,
        .timer_num = LED_TIMER,
        .freq_hz = LED_FREQUENCY_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&timer_cfg);
    if (err == ESP_OK) {
        s_timer_configured = true;
    }
    return err;
}

static esp_err_t set_duty(led_handle_t led, uint32_t duty)
{
    esp_err_t err = ledc_set_duty(LED_SPEED_MODE, led->channel, duty);
    if (err != ESP_OK) {
        return err;
    }
    return ledc_update_duty(LED_SPEED_MODE, led->channel);
}

esp_err_t led_new(gpio_num_t gpio_num, led_handle_t *out_led)
{
    if (out_led == NULL || !GPIO_IS_VALID_OUTPUT_GPIO(gpio_num)) {
        return ESP_ERR_INVALID_ARG;
    }

    int channel = -1;
    for (int i = 0; i < LEDC_CHANNEL_MAX; i++) {
        if (!(s_used_channels & (1U << i))) {
            channel = i;
            break;
        }
    }
    if (channel < 0) {
        return ESP_ERR_NOT_FOUND;
    }

    esp_err_t err = configure_timer();
    if (err != ESP_OK) {
        return err;
    }

    led_handle_t led = calloc(1, sizeof(*led));
    if (led == NULL) {
        return ESP_ERR_NO_MEM;
    }
    led->channel = (ledc_channel_t)channel;
    led->last_intensity = 100;

    const ledc_channel_config_t channel_cfg = {
        .gpio_num = gpio_num,
        .speed_mode = LED_SPEED_MODE,
        .channel = led->channel,
        .timer_sel = LED_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    err = ledc_channel_config(&channel_cfg);
    if (err != ESP_OK) {
        free(led);
        return err;
    }

    s_used_channels |= 1U << channel;
    *out_led = led;
    return ESP_OK;
}

esp_err_t led_delete(led_handle_t led)
{
    if (led == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t err = ledc_stop(LED_SPEED_MODE, led->channel, 0);
    s_used_channels &= ~(1U << led->channel);
    free(led);
    return err;
}

esp_err_t led_on(led_handle_t led)
{
    return led_set_intensity(led, 100);
}

esp_err_t led_off(led_handle_t led)
{
    return led_set_intensity(led, 0);
}

esp_err_t led_set_intensity(led_handle_t led, uint8_t percent)
{
    if (led == NULL || percent > 100) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t err = set_duty(led, (uint32_t)percent * LED_MAX_DUTY / 100);
    if (err == ESP_OK) {
        led->intensity = percent;
        if (percent > 0) {
            led->last_intensity = percent;
        }
    }
    return err;
}

esp_err_t led_toggle(led_handle_t led)
{
    if (led == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return led_set_intensity(led, led->intensity > 0 ? 0 : led->last_intensity);
}
