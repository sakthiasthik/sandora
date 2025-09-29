// #ifndef MPU6050_H
// #define MPU6050_H

// #include "esp_err.h"

// #define MPU6050_I2C_ADDR        0x68  // Default address
// #define MPU6050_SDA_GPIO        8
// #define MPU6050_SCL_GPIO        9
// #define MPU6050_I2C_PORT        I2C_NUM_0

// typedef struct {
//     float accel_x;
//     float accel_y;
//     float accel_z;
//     float gyro_x;
//     float gyro_y;
//     float gyro_z;
//     float temperature;
// } mpu6050_data_t;

// esp_err_t mpu6050_init(void);
// esp_err_t mpu6050_read_sensor(mpu6050_data_t *data);

// #endif // MPU6050_H






#ifndef MPU6050_H
#define MPU6050_H

#include "driver/i2c.h"
#include <stdbool.h>

#define MPU6050_I2C_ADDR        0x68
#define MPU6050_I2C_PORT        I2C_NUM_0
#define MPU6050_SDA_GPIO        8
#define MPU6050_SCL_GPIO        9
#define MPU6050_I2C_FREQ_HZ     400000  // 400kHz (can reduce to 100kHz if needed)

/**
 * Struct for storing angles or orientation readings
 */
typedef struct {
    float angle_x;
    float angle_y;
    float angle_z;
} mpu6050_angles_t;

/**
 * Initialize the MPU6050 (I2C setup + sensor wake etc.)
 * Returns true on success, false on error
 */
bool mpu6050_init(void);

/**
 * Read raw accelerometer + gyro values
 * accel_x, accel_y, accel_z: pointers for accelerometer raw ints
 * gyro_x, gyro_y, gyro_z: pointers for gyroscope raw ints
 * Returns true if read succeeded
 */
bool mpu6050_read_raw(int16_t* accel_x, int16_t* accel_y, int16_t* accel_z,
                      int16_t* gyro_x, int16_t* gyro_y, int16_t* gyro_z);

/**
 * Compute filtered angles (pitch/roll) based on raw data
 * Uses complementary filter
 * Returns true if succeeded
 */
bool mpu6050_get_angles(mpu6050_angles_t *angles);

/**
 * Optional: calibrate gyro offsets (static, i.e. call when sensor is stationary)
 */
void mpu6050_calibrate_gyro(void);

#endif // MPU6050_H
