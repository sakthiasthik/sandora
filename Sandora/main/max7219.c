#include "max7219.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "MAX7219";

#define REG_NOOP         0x00
#define REG_DIGIT0       0x01
#define REG_DIGIT1       0x02
#define REG_DIGIT2       0x03
#define REG_DIGIT3       0x04
#define REG_DIGIT4       0x05
#define REG_DIGIT5       0x06
#define REG_DIGIT6       0x07
#define REG_DIGIT7       0x08
#define REG_DECODE_MODE  0x09
#define REG_INTENSITY    0x0A
#define REG_SCAN_LIMIT   0x0B
#define REG_SHUTDOWN     0x0C
#define REG_DISPLAY_TEST 0x0F

static spi_device_handle_t spi_dev = NULL;

// Maintain local buffer of LEDs
static uint8_t matrix_buffer[MAX7219_NUM_DEVICES][8] = { {0} };

void max7219_write_reg(uint8_t device, uint8_t reg, uint8_t data)
{
    // prepare data for all devices in chain; for devices not being written, send NOOP
    uint8_t tx_data[MAX7219_NUM_DEVICES * 2];
    for (int i = 0; i < MAX7219_NUM_DEVICES; i++) {
        if (i == device) {
            // note: chain order: device 0 is the one closest to MCU (first to get shifted)
            // But in spi write, first pair corresponds to device farthest in chain; adjust accordingly
            tx_data[(MAX7219_NUM_DEVICES - 1 - i) * 2]     = reg;
            tx_data[(MAX7219_NUM_DEVICES - 1 - i) * 2 + 1] = data;
        } else {
            tx_data[(MAX7219_NUM_DEVICES - 1 - i) * 2]     = REG_NOOP;
            tx_data[(MAX7219_NUM_DEVICES - 1 - i) * 2 + 1] = 0;
        }
    }

    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = MAX7219_NUM_DEVICES * 16;  // bits (2 bytes * number of devices)
    t.tx_buffer = tx_data;

    esp_err_t ret = spi_device_transmit(spi_dev, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "spi_device_transmit failed: %d", ret);
    }
}

void max7219_clear(uint8_t device)
{
    if (device >= MAX7219_NUM_DEVICES) return;
    for (int row = 0; row < 8; row++) {
        matrix_buffer[device][row] = 0;
        max7219_write_reg(device, REG_DIGIT0 + row, 0x00);
    }
}

void max7219_set_intensity(uint8_t intensity)
{
    if (intensity > 15) intensity = 15;
    // apply to all devices
    for (uint8_t dev = 0; dev < MAX7219_NUM_DEVICES; dev++) {
        max7219_write_reg(dev, REG_INTENSITY, intensity);
    }
}

void max7219_shutdown(bool enable)
{
    // enable == true => shutdown mode
    uint8_t data = enable ? 0x00 : 0x01;
    for (uint8_t dev = 0; dev < MAX7219_NUM_DEVICES; dev++) {
        max7219_write_reg(dev, REG_SHUTDOWN, data);
    }
}

bool max7219_get_led(uint8_t device, uint8_t x, uint8_t y)
{
    if (device >= MAX7219_NUM_DEVICES || x > 7 || y > 7) return false;
    return (matrix_buffer[device][y] & (1 << x)) != 0;
}

void max7219_set_led(uint8_t device, uint8_t x, uint8_t y, bool state)
{
    if (device >= MAX7219_NUM_DEVICES || x > 7 || y > 7) return;
    if (state) {
        matrix_buffer[device][y] |= (1 << x);
    } else {
        matrix_buffer[device][y] &= ~(1 << x);
    }
    max7219_write_reg(device, REG_DIGIT0 + y, matrix_buffer[device][y]);
}

void max7219_init(void)
{
    esp_err_t ret;

    // initialize SPI bus
    spi_bus_config_t buscfg = {
        .mosi_io_num = MAX7219_MOSI_PIN,
        .miso_io_num = -1,   // MAX7219 doesn't use MISO
        .sclk_io_num = MAX7219_CLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = MAX7219_NUM_DEVICES * 2,
    };

    // Use SPI2_HOST or HSPI_HOST depending on C3; pick one (SPI2 is generic)
    ret = spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_initialize failed: %d", ret);
        return;
    }

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 10000000,  // 10 MHz (you can adjust)
        .mode = 0,                   // SPI mode 0
        .spics_io_num = MAX7219_CS_PIN,
        .queue_size = 1,
    };

    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi_dev);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_add_device failed: %d", ret);
        return;
    }

    // Now send initialization commands
    // Shutdown off
    max7219_shutdown(false);
    // No decode mode
    for (uint8_t dev = 0; dev < MAX7219_NUM_DEVICES; dev++) {
        max7219_write_reg(dev, REG_DECODE_MODE, 0x00);
    }
    // Scan limit = all digits (rows)
    for (uint8_t dev = 0; dev < MAX7219_NUM_DEVICES; dev++) {
        max7219_write_reg(dev, REG_SCAN_LIMIT, 0x07);
    }
    // Intensity low
    max7219_set_intensity(5);
    // Clear displays
    for (uint8_t dev = 0; dev < MAX7219_NUM_DEVICES; dev++) {
        max7219_clear(dev);
    }

    ESP_LOGI(TAG, "MAX7219 initialized");
}
