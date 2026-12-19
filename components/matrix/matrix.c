#include "matrix.h"

#include "driver/spi_master.h"
#include "esp_log.h"

#define MATRIX_SPI_HOST SPI2_HOST
#define MATRIX_SPI_CLOCK_HZ (1 * 1000 * 1000)

static const char *TAG = "matrix";
static spi_device_handle_t s_spi_device;

static esp_err_t write_register(spi_device_handle_t device, uint8_t address, uint8_t value)
{
    const uint8_t data[] = {address, value};
    spi_transaction_t transaction = {
        .length = sizeof(data) * 8,
        .tx_buffer = data,
    };
    return spi_device_polling_transmit(device, &transaction);
}

static void log_cleanup_error(const char *operation, esp_err_t err)
{
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s failed: %s", operation, esp_err_to_name(err));
    }
}

esp_err_t matrix_init(gpio_num_t din_gpio, gpio_num_t clk_gpio, gpio_num_t cs_gpio)
{
    if (!GPIO_IS_VALID_OUTPUT_GPIO(din_gpio) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(clk_gpio) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(cs_gpio) ||
        din_gpio == clk_gpio || din_gpio == cs_gpio || clk_gpio == cs_gpio) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_spi_device != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    const spi_bus_config_t bus_config = {
        .mosi_io_num = din_gpio,
        .miso_io_num = -1,
        .sclk_io_num = clk_gpio,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    esp_err_t err = spi_bus_initialize(MATRIX_SPI_HOST, &bus_config, SPI_DMA_DISABLED);
    if (err != ESP_OK) {
        return err;
    }

    const spi_device_interface_config_t device_config = {
        .clock_speed_hz = MATRIX_SPI_CLOCK_HZ,
        .mode = 0,
        .spics_io_num = cs_gpio,
        .queue_size = 1,
    };
    spi_device_handle_t device = NULL;
    err = spi_bus_add_device(MATRIX_SPI_HOST, &device_config, &device);
    if (err != ESP_OK) {
        log_cleanup_error("SPI bus cleanup", spi_bus_free(MATRIX_SPI_HOST));
        return err;
    }

    const uint8_t initial_registers[][2] = {
        {0x0F, 0x00}, // Disable display test
        {0x0C, 0x00}, // Shutdown while configuring
        {0x09, 0x00}, // No BCD decode
        {0x0B, 0x07}, // Scan all eight rows
        {0x0A, 0x08}, // Medium intensity
    };
    for (size_t i = 0; err == ESP_OK && i < sizeof(initial_registers) / sizeof(initial_registers[0]); i++) {
        err = write_register(device, initial_registers[i][0], initial_registers[i][1]);
    }
    for (uint8_t row = 0; err == ESP_OK && row < 8; row++) {
        err = write_register(device, row + 1, 0x00);
    }
    if (err == ESP_OK) {
        err = write_register(device, 0x0C, 0x01); // Normal operation
    }
    if (err != ESP_OK) {
        log_cleanup_error("SPI device cleanup", spi_bus_remove_device(device));
        log_cleanup_error("SPI bus cleanup", spi_bus_free(MATRIX_SPI_HOST));
        return err;
    }

    s_spi_device = device;
    return ESP_OK;
}

esp_err_t matrix_show(const uint8_t rows[8], uint8_t rotate)
{
    if (rows == NULL || rotate > 3) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_spi_device == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t rotated_rows[8] = {0};
    /* Counter-rotate the pixels to compensate for the panel's orientation. */
    for (uint8_t row = 0; row < 8; row++) {
        for (uint8_t column = 0; column < 8; column++) {
            if ((rows[row] & (1U << (7 - column))) == 0) {
                continue;
            }

            uint8_t destination_row;
            uint8_t destination_column;
            switch (rotate) {
            case 1:
                destination_row = 7 - column;
                destination_column = row;
                break;
            case 2:
                destination_row = 7 - row;
                destination_column = 7 - column;
                break;
            case 3:
                destination_row = column;
                destination_column = 7 - row;
                break;
            default:
                destination_row = row;
                destination_column = column;
                break;
            }
            rotated_rows[destination_row] |= (uint8_t)(1U << (7 - destination_column));
        }
    }

    for (uint8_t row = 0; row < 8; row++) {
        esp_err_t err = write_register(s_spi_device, row + 1, rotated_rows[row]);
        if (err != ESP_OK) {
            return err;
        }
    }
    return ESP_OK;
}

esp_err_t matrix_clear(void)
{
    const uint8_t blank_rows[8] = {0};
    return matrix_show(blank_rows, 0);
}

esp_err_t matrix_intensity(uint8_t intensity)
{
    if (intensity > 15) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_spi_device == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    return write_register(s_spi_device, 0x0A, intensity);
}
