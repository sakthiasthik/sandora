// #include "mpu6050.h"
// #include "driver/i2c.h"
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_log.h"

// static const char *TAG = "MPU6050";

// // Register addresses
// #define MPU6050_PWR_MGMT_1      0x6B
// #define MPU6050_ACCEL_XOUT_H    0x3B

// static esp_err_t mpu6050_write_byte(uint8_t reg, uint8_t data)
// {
//     i2c_cmd_handle_t cmd = i2c_cmd_link_create();
//     esp_err_t ret;

//     i2c_master_start(cmd);
//     i2c_master_write_byte(cmd, (MPU6050_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
//     i2c_master_write_byte(cmd, reg, true);
//     i2c_master_write_byte(cmd, data, true);
//     i2c_master_stop(cmd);

//     ret = i2c_master_cmd_begin(MPU6050_I2C_PORT, cmd, pdMS_TO_TICKS(1000));
//     i2c_cmd_link_delete(cmd);
//     return ret;
// }

// static esp_err_t mpu6050_read_bytes(uint8_t reg, uint8_t *data, size_t len)
// {
//     i2c_cmd_handle_t cmd = i2c_cmd_link_create();
//     esp_err_t ret;

//     i2c_master_start(cmd);
//     i2c_master_write_byte(cmd, (MPU6050_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
//     i2c_master_write_byte(cmd, reg, true);
//     i2c_master_start(cmd);
//     i2c_master_write_byte(cmd, (MPU6050_I2C_ADDR << 1) | I2C_MASTER_READ, true);
//     i2c_master_read(cmd, data, len, I2C_MASTER_LAST_NACK);
//     i2c_master_stop(cmd);

//     ret = i2c_master_cmd_begin(MPU6050_I2C_PORT, cmd, pdMS_TO_TICKS(1000));
//     i2c_cmd_link_delete(cmd);
//     return ret;
// }

// esp_err_t mpu6050_init(void)
// {
//     i2c_config_t conf = {
//         .mode = I2C_MODE_MASTER,
//         .sda_io_num = MPU6050_SDA_GPIO,
//         .scl_io_num = MPU6050_SCL_GPIO,
//         .sda_pullup_en = GPIO_PULLUP_ENABLE,
//         .scl_pullup_en = GPIO_PULLUP_ENABLE,
//         .master.clk_speed = 400000,
//     };
//     ESP_ERROR_CHECK(i2c_param_config(MPU6050_I2C_PORT, &conf));
//     ESP_ERROR_CHECK(i2c_driver_install(MPU6050_I2C_PORT, I2C_MODE_MASTER, 0, 0, 0));

//     // Wake up MPU6050 from sleep
//     esp_err_t ret = mpu6050_write_byte(MPU6050_PWR_MGMT_1, 0x00);
//     if (ret == ESP_OK) {
//         ESP_LOGI(TAG, "MPU6050 initialized");
//     } else {
//         ESP_LOGE(TAG, "Failed to initialize MPU6050");
//     }
//     return ret;
// }

// esp_err_t mpu6050_read_sensor(mpu6050_data_t *sensor_data)
// {
//     uint8_t raw[14];
//     esp_err_t ret = mpu6050_read_bytes(MPU6050_ACCEL_XOUT_H, raw, 14);
//     if (ret != ESP_OK) return ret;

//     // sensor_data->accel_x = (raw[0] << 8) | raw[1];
//     // sensor_data->accel_y = (raw[2] << 8) | raw[3];
//     // sensor_data->accel_z = (raw[4] << 8) | raw[5];
//     // sensor_data->temperature_raw = (raw[6] << 8) | raw[7];
//     // sensor_data->gyro_x = (raw[8] << 8) | raw[9];
//     // sensor_data->gyro_y = (raw[10] << 8) | raw[11];
//     // sensor_data->gyro_z = (raw[12] << 8) | raw[13];

//     int16_t ax = (raw[0] << 8) | raw[1];
//     int16_t ay = (raw[2] << 8) | raw[3];
//     int16_t az = (raw[4] << 8) | raw[5];
//     int16_t temp_raw = (raw[6] << 8) | raw[7];
//     int16_t gx = (raw[8] << 8) | raw[9];
//     int16_t gy = (raw[10] << 8) | raw[11];
//     int16_t gz = (raw[12] << 8) | raw[13];

//     // Convert to real-world units
//     sensor_data->accel_x = ax / 16384.0f;
//     sensor_data->accel_y = ay / 16384.0f;
//     sensor_data->accel_z = az / 16384.0f;

//     sensor_data->temperature = (temp_raw / 340.0f) + 36.53f;

//     sensor_data->gyro_x = gx / 131.0f;
//     sensor_data->gyro_y = gy / 131.0f;
//     sensor_data->gyro_z = gz / 131.0f;

//     return ESP_OK;
// }
















#include "mpu6050.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <math.h>
#include <string.h>

static const char *TAG = "MPU6050";

// Registers
#define REG_PWR_MGMT_1     0x6B
#define REG_SMPLRT_DIV     0x19
#define REG_CONFIG         0x1A
#define REG_GYRO_CONFIG    0x1B
#define REG_ACCEL_CONFIG   0x1C
#define REG_ACCEL_XOUT_H   0x3B

// offsets for gyro
static int16_t gyro_offset_x = 0;
static int16_t gyro_offset_y = 0;
static int16_t gyro_offset_z = 0;

static float angle_x = 0.0f;
static float angle_y = 0.0f;

// Time keeping for complementary filter
static int64_t last_time_ms = 0;

static esp_err_t write_reg(uint8_t reg, uint8_t data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    esp_err_t ret;

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);

    ret = i2c_master_cmd_begin(MPU6050_I2C_PORT, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t read_regs(uint8_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    esp_err_t ret;

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    // repeated start
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_I2C_ADDR << 1) | I2C_MASTER_READ, true);
    if (len > 1) {
        i2c_master_read(cmd, data, len - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, data + len - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);

    ret = i2c_master_cmd_begin(MPU6050_I2C_PORT, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

bool mpu6050_init(void)
{
    esp_err_t err;

    // configure I2C 
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = MPU6050_SDA_GPIO,
        .scl_io_num = MPU6050_SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = MPU6050_I2C_FREQ_HZ,
    };
    err = i2c_param_config(MPU6050_I2C_PORT, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_param_config failed: %d", err);
        return false;
    }
    err = i2c_driver_install(MPU6050_I2C_PORT, conf.mode, 0, 0, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_driver_install failed: %d", err);
        return false;
    }

    // Wake up MPU6050
    err = write_reg(REG_PWR_MGMT_1, 0x00);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to wake up MPU6050");
        return false;
    }

    // Set sample rate divider
    write_reg(REG_SMPLRT_DIV, 7);  // sample rate = 1kHz/(1+7) = 125Hz

    // gyro config ±250 dps
    write_reg(REG_GYRO_CONFIG, 0x00);

    // accel config ±2g
    write_reg(REG_ACCEL_CONFIG, 0x00);

    // config: DLPF = 42Hz (CONFIG = 3)
    write_reg(REG_CONFIG, 0x03);

    ESP_LOGI(TAG, "MPU6050 initialized");
    return true;
}

bool mpu6050_read_raw(int16_t* accel_x, int16_t* accel_y, int16_t* accel_z,
                      int16_t* gyro_x, int16_t* gyro_y, int16_t* gyro_z)
{
    uint8_t buf[14];
    esp_err_t err = read_regs(REG_ACCEL_XOUT_H, buf, 14);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "read_regs error: %d", err);
        return false;
    }
    *accel_x = (int16_t)( (buf[0] << 8) | buf[1] );
    *accel_y = (int16_t)( (buf[2] << 8) | buf[3] );
    *accel_z = (int16_t)( (buf[4] << 8) | buf[5] );

    *gyro_x  = (int16_t)( (buf[8] << 8) | buf[9] );
    *gyro_y  = (int16_t)( (buf[10] << 8) | buf[11] );
    *gyro_z  = (int16_t)( (buf[12] << 8) | buf[13] );
    return true;
}

bool mpu6050_get_angles(mpu6050_angles_t *angles)
{
    int16_t ax, ay, az, gx, gy, gz;
    if (!mpu6050_read_raw(&ax, &ay, &az, &gx, &gy, &gz)) {
        return false;
    }

    // Convert to G's / dps
    float accel_x_g = ax / 16384.0f;
    float accel_y_g = ay / 16384.0f;
    float accel_z_g = az / 16384.0f;

    float gyro_x_dps = (gx - gyro_offset_x) / 131.0f;  // for ±250 dps
    float gyro_y_dps = (gy - gyro_offset_y) / 131.0f;

    // accelerometer angles
    float pitch_acc = atan2f(accel_y_g, sqrtf(accel_x_g * accel_x_g + accel_z_g * accel_z_g)) * 180.0f / M_PI;
    float roll_acc  = atan2f(-accel_x_g, accel_z_g) * 180.0f / M_PI;

    int64_t now_ms = esp_timer_get_time() / 1000;  // ms
    float dt = 0.0f;
    if (last_time_ms != 0) {
        dt = (now_ms - last_time_ms) / 1000.0f;
    } else {
        dt = 0.01f;
    }
    last_time_ms = now_ms;

    const float alpha = 0.96f;
    angle_x = alpha * (angle_x + gyro_x_dps * dt) + (1.0f - alpha) * pitch_acc;
    angle_y = alpha * (angle_y + gyro_y_dps * dt) + (1.0f - alpha) * roll_acc;

    angles->angle_x = angle_x;
    angles->angle_y = angle_y;
    angles->angle_z = 0.0f;
    return true;
}

void mpu6050_calibrate_gyro(void)
{
    const int samples = 1000;
    int64_t sum_x = 0, sum_y = 0, sum_z = 0;
    int16_t ax, ay, az, gx, gy, gz;
    for (int i = 0; i < samples; i++) {
        if (!mpu6050_read_raw(&ax, &ay, &az, &gx, &gy, &gz)) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        sum_x += gx;
        sum_y += gy;
        sum_z += gz;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    gyro_offset_x = (int16_t)(sum_x / samples);
    gyro_offset_y = (int16_t)(sum_y / samples);
    gyro_offset_z = (int16_t)(sum_z / samples);
    ESP_LOGI(TAG, "Gyro calibration done: %d, %d, %d", gyro_offset_x, gyro_offset_y, gyro_offset_z);
}
