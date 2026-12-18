#include "dht11.h"

#include <stdint.h>
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TIMEOUT_US 100

static const char *TAG = "dht11";

/* Wait while the line is at `level`; returns elapsed us or -1 on timeout. */
static int wait_while(gpio_num_t gpio, int level)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(gpio) == level) {
        if (esp_timer_get_time() - start > TIMEOUT_US) {
            return -1;
        }
    }
    return (int)(esp_timer_get_time() - start);
}

static esp_err_t read_frame(gpio_num_t gpio, uint8_t data[5])
{
    /* Start signal: pull low >= 18 ms, then release */
    gpio_set_level(gpio, 0);
    vTaskDelay(pdMS_TO_TICKS(20));

    static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    esp_err_t err = ESP_OK;

    portENTER_CRITICAL(&mux);
    gpio_set_level(gpio, 1);
    esp_rom_delay_us(30);

    /* Sensor response: ~80 us low, ~80 us high */
    if (wait_while(gpio, 1) < 0 || wait_while(gpio, 0) < 0 || wait_while(gpio, 1) < 0) {
        err = ESP_ERR_TIMEOUT;
    }

    for (int i = 0; err == ESP_OK && i < 40; i++) {
        /* Each bit: ~50 us low, then high for ~27 us (0) or ~70 us (1) */
        if (wait_while(gpio, 0) < 0) {
            err = ESP_ERR_TIMEOUT;
            break;
        }
        int high = wait_while(gpio, 1);
        if (high < 0) {
            err = ESP_ERR_TIMEOUT;
            break;
        }
        data[i / 8] <<= 1;
        if (high > 40) {
            data[i / 8] |= 1;
        }
    }
    portEXIT_CRITICAL(&mux);
    return err;
}

esp_err_t dht11_read(gpio_num_t gpio_num, float *temperature, float *humidity)
{
    if (!temperature || !humidity) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = gpio_set_direction(gpio_num, GPIO_MODE_INPUT_OUTPUT_OD);
    if (err != ESP_OK) {
        return err;
    }
    gpio_set_pull_mode(gpio_num, GPIO_PULLUP_ONLY);

    uint8_t data[5] = {0};
    err = read_frame(gpio_num, data);
    gpio_set_level(gpio_num, 1);
    if (err != ESP_OK) {
        return err;
    }

    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) {
        return ESP_ERR_INVALID_CRC;
    }

    *humidity = data[0] + data[1] / 10.0f;
    float t = data[2] + (data[3] & 0x7F) / 10.0f;
    *temperature = (data[3] & 0x80) ? -t : t;
    return ESP_OK;
}

esp_err_t dht11_log(gpio_num_t gpio_num)
{
    float temperature, humidity;
    esp_err_t err = dht11_read(gpio_num, &temperature, &humidity);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Temperature: %.1f C, humidity: %.1f %%", temperature, humidity);
    } else {
        ESP_LOGW(TAG, "Read failed: %s", esp_err_to_name(err));
    }
    return err;
}
