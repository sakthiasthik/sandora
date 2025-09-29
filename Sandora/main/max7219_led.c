// // // #include "driver/spi_master.h"
// // // #include "driver/gpio.h"
// // // #include "max7219_led.h"

// // // #define MAX7219_MOSI_PIN 6
// // // #define MAX7219_CLK_PIN  4
// // // #define MAX7219_CS_PIN   7

// // // static spi_device_handle_t spi;

// // // // Send a command/data to both chained MAX7219 devices
// // // static void max7219_send_2x(uint8_t addr1, uint8_t data1, uint8_t addr2, uint8_t data2) {
// // //     uint8_t tx_data[4] = {addr2, data2, addr1, data1}; // Right matrix first, then left
// // //     spi_transaction_t t = {
// // //         .length = 32,
// // //         .tx_buffer = tx_data,
// // //     };
// // //     spi_device_transmit(spi, &t);
// // // }

// // // void max7219_init(void) {
// // //     spi_bus_config_t buscfg = {
// // //         .mosi_io_num = MAX7219_MOSI_PIN,
// // //         .miso_io_num = -1,
// // //         .sclk_io_num = MAX7219_CLK_PIN,
// // //         .quadwp_io_num = -1,
// // //         .quadhd_io_num = -1,
// // //         .max_transfer_sz = 32,
// // //     };

// // //     spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

// // //     spi_device_interface_config_t devcfg = {
// // //         .clock_speed_hz = 1 * 1000 * 1000, // 1 MHz
// // //         .mode = 0,
// // //         .spics_io_num = MAX7219_CS_PIN,
// // //         .queue_size = 7,
// // //     };

// // //     spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

// // //     // Init commands for both devices
// // //     max7219_send_2x(0x0F, 0x00, 0x0F, 0x00); // display test off
// // //     max7219_send_2x(0x09, 0x00, 0x09, 0x00); // decode mode none
// // //     max7219_send_2x(0x0B, 0x07, 0x0B, 0x07); // scan limit = 7 (all rows)
// // //     max7219_send_2x(0x0C, 0x01, 0x0C, 0x01); // shutdown register: normal operation
// // //     max7219_send_2x(0x0A, 0x08, 0x0A, 0x08); // intensity medium

// // //     // Clear both displays
// // //     for (uint8_t i = 1; i <= 8; i++) {
// // //         max7219_send_2x(i, 0x00, i, 0x00);
// // //     }
// // // }

// // // // Simple hourglass pattern for left and right 8x8 matrices (mirror)
// // // static const uint8_t hourglass_left[8] = {
// // //     0xFF, // 11111111
// // //     0x81, // 10000001
// // //     0x42, // 01000010
// // //     0x24, // 00100100
// // //     0x24, // 00100100
// // //     0x42, // 01000010
// // //     0x81, // 10000001
// // //     0xFF  // 11111111
// // // };

// // // static const uint8_t hourglass_right[8] = {
// // //     0xFF,
// // //     0x81,
// // //     0x42,
// // //     0x24,
// // //     0x24,
// // //     0x42,
// // //     0x81,
// // //     0xFF
// // // };

// // // void max7219_display_hourglass(void) {
// // //     for (uint8_t row = 1; row <= 8; row++) {
// // //         max7219_send_2x(row, hourglass_right[row - 1], row, hourglass_left[row - 1]);
// // //     }
// // // }

// // // #include <stdint.h>
// // // #include <stdbool.h>
// // // #include "freertos/FreeRTOS.h"
// // // #include "freertos/task.h"

// // // // Keep the previous code, just add below after max7219_display_hourglass()

// // // // Hourglass full pattern (all LEDs ON in hourglass shape)
// // // static const uint8_t hourglass_full[8] = {
// // //     0xFF, // 11111111
// // //     0x81, // 10000001
// // //     0x42, // 01000010
// // //     0x24, // 00100100
// // //     0x24, // 00100100
// // //     0x42, // 01000010
// // //     0x81, // 10000001
// // //     0xFF  // 11111111
// // // };

// // // // All LEDs OFF for bottom matrix initially
// // // static const uint8_t hourglass_empty[8] = {0,0,0,0,0,0,0,0};

// // // void max7219_animate_hourglass_sand(int delay_ms) {
// // //     // Start with top full, bottom empty
// // //     uint8_t top[8];
// // //     uint8_t bottom[8];
// // //     for (int i = 0; i < 8; i++) {
// // //         top[i] = hourglass_full[i];
// // //         bottom[i] = hourglass_empty[i];
// // //     }

// // //     for (int step = 0; step <= 8; step++) {
// // //         // Update rows according to step:
// // //         // Turn OFF row (step-1) in top (if step>0)
// // //         if (step > 0 && step <= 8) {
// // //             top[step - 1] = 0x00;
// // //         }
// // //         // Turn ON row (step-1) in bottom (if step>0)
// // //         if (step > 0 && step <= 8) {
// // //             bottom[step - 1] = hourglass_full[step - 1];
// // //         }

// // //         // Send updated rows to MAX7219 (right matrix = bottom, left matrix = top)
// // //         for (uint8_t row = 1; row <= 8; row++) {
// // //             max7219_send_2x(row, bottom[row - 1], row, top[row - 1]);
// // //         }
// // //         vTaskDelay(pdMS_TO_TICKS(delay_ms));
// // //     }
// // // }


















// // #include "driver/spi_master.h"
// // #include "driver/gpio.h"
// // #include "max7219_led.h"
// // #include "freertos/FreeRTOS.h"
// // #include "freertos/task.h"
// // #include <string.h>

// // #define MAX7219_MOSI_PIN 6
// // #define MAX7219_CLK_PIN 4
// // #define MAX7219_CS_PIN 7

// // static spi_device_handle_t spi;

// // static void max7219_send_2x(uint8_t addr1, uint8_t data1, uint8_t addr2, uint8_t data2) {
// //     // Send to two chained MAX7219 devices: right first, then left
// //     uint8_t tx_data[4] = {addr2, data2, addr1, data1};
// //     spi_transaction_t t = {
// //         .length = 32,
// //         .tx_buffer = tx_data,
// //     };
// //     spi_device_transmit(spi, &t);
// // }

// // void max7219_init(void) {
// //     spi_bus_config_t buscfg = {
// //         .mosi_io_num = MAX7219_MOSI_PIN,
// //         .miso_io_num = -1,
// //         .sclk_io_num = MAX7219_CLK_PIN,
// //         .quadwp_io_num = -1,
// //         .quadhd_io_num = -1,
// //         .max_transfer_sz = 32,
// //     };

// //     spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

// //     spi_device_interface_config_t devcfg = {
// //         .clock_speed_hz = 1 * 1000 * 1000, // 1 MHz
// //         .mode = 0,
// //         .spics_io_num = MAX7219_CS_PIN,
// //         .queue_size = 7,
// //     };

// //     spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

// //     // Initialize both MAX7219 devices
// //     max7219_send_2x(0x0F, 0x00, 0x0F, 0x00); // Display test off
// //     max7219_send_2x(0x09, 0x00, 0x09, 0x00); // No decode mode
// //     max7219_send_2x(0x0B, 0x07, 0x0B, 0x07); // Scan limit 7 (all digits)
// //     max7219_send_2x(0x0C, 0x01, 0x0C, 0x01); // Shutdown mode: normal operation
// //     max7219_send_2x(0x0A, 0x08, 0x0A, 0x08); // Intensity medium

// //     // Clear displays
// //     for (uint8_t i = 1; i <= 8; i++) {
// //         max7219_send_2x(i, 0x00, i, 0x00);
// //     }
// // }

// // static void display_matrices(uint8_t top[8], uint8_t bottom[8]) {
// //     // Left matrix = top, right matrix = bottom
// //     for (uint8_t row = 1; row <= 8; row++) {
// //         max7219_send_2x(row, bottom[row - 1], row, top[row - 1]);
// //     }
// // }

// // static void fill_top_sand(uint8_t top[8]) {
// //     for (int i = 0; i < 8; i++) {
// //         top[i] = 0xFF; // All LEDs ON in each row (full sand)
// //     }
// // }

// // static void clear_bottom_sand(uint8_t bottom[8]) {
// //     memset(bottom, 0, 8);
// // }

// // void max7219_hourglass_sand_animation(int delay_ms) {
// //     uint8_t top[8];
// //     uint8_t bottom[8];
// //     fill_top_sand(top);
// //     clear_bottom_sand(bottom);

// //     display_matrices(top, bottom);
// //     vTaskDelay(pdMS_TO_TICKS(1000)); // Pause before animation

// //     // Animate sand falling diagonally (45° tilt)
// //     // Sand moves from top-right of top matrix to bottom-left of bottom matrix
    
// //     for (int step = 0; step < 15; step++) {
// //         for (int row = 0; row < 8; row++) {
// //             int col = step - row;
// //             if (col < 0 || col > 7) continue;

// //             // Turn OFF sand pixel in top matrix (grain fell)
// //             top[row] &= ~(1 << col);

// //             // Calculate column in bottom matrix where sand grain lands
// //             int col_bottom = 7 - col;
// //             if (col_bottom >= 0 && col_bottom < 8) {
// //                 bottom[row] |= (1 << col_bottom);
// //             }
// //         }
// //         display_matrices(top, bottom);
// //         vTaskDelay(pdMS_TO_TICKS(delay_ms));
// //     }
// // }






// #include "driver/spi_master.h"
// #include "driver/gpio.h"
// #include "max7219_led.h"
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include <string.h>

// #define MAX7219_MOSI_PIN 6
// #define MAX7219_CLK_PIN 4
// #define MAX7219_CS_PIN 7

// static spi_device_handle_t spi;

// static void max7219_send_2x(uint8_t addr1, uint8_t data1, uint8_t addr2, uint8_t data2) {
//     // Send data: first byte = right matrix, second byte = left matrix (since SPI chain)
//     uint8_t tx_data[4] = {addr2, data2, addr1, data1};
//     spi_transaction_t t = {
//         .length = 32,
//         .tx_buffer = tx_data,
//     };
//     spi_device_transmit(spi, &t);
// }

// void max7219_init(void) {
//     spi_bus_config_t buscfg = {
//         .mosi_io_num = MAX7219_MOSI_PIN,
//         .miso_io_num = -1,
//         .sclk_io_num = MAX7219_CLK_PIN,
//         .quadwp_io_num = -1,
//         .quadhd_io_num = -1,
//         .max_transfer_sz = 32,
//     };

//     spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

//     spi_device_interface_config_t devcfg = {
//         .clock_speed_hz = 1 * 1000 * 1000,
//         .mode = 0,
//         .spics_io_num = MAX7219_CS_PIN,
//         .queue_size = 7,
//     };

//     spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

//     max7219_send_2x(0x0F, 0x00, 0x0F, 0x00); // Display test off
//     max7219_send_2x(0x09, 0x00, 0x09, 0x00); // No decode mode
//     max7219_send_2x(0x0B, 0x07, 0x0B, 0x07); // Scan limit 7
//     max7219_send_2x(0x0C, 0x01, 0x0C, 0x01); // Normal operation
//     max7219_send_2x(0x0A, 0x08, 0x0A, 0x08); // Medium intensity

//     // Clear both matrices initially
//     for (uint8_t i = 1; i <= 8; i++) {
//         max7219_send_2x(i, 0x00, i, 0x00);
//     }
// }

// static void display_matrices(uint8_t left[8], uint8_t right[8]) {
//     // Now left matrix = first MAX7219 connected (to ESP32)
//     // right matrix = second MAX7219 chained
//     for (uint8_t row = 1; row <= 8; row++) {
//         max7219_send_2x(row, right[row - 1], row, left[row - 1]);
//     }
// }

// static void fill_matrix(uint8_t matrix[8]) {
//     for (int i = 0; i < 8; i++) {
//         matrix[i] = 0xFF; // All LEDs ON
//     }
// }

// static void clear_matrix(uint8_t matrix[8]) {
//     memset(matrix, 0, 8);
// }

// void max7219_hourglass_sand_animation(int delay_ms) {
//     uint8_t left[8];
//     uint8_t right[8];
//     fill_matrix(left);   // Left matrix starts full
//     clear_matrix(right); // Right matrix starts empty

//     display_matrices(left, right);
//     vTaskDelay(pdMS_TO_TICKS(1000));

//     // Animate sand falling grain by grain diagonally from left to right matrix

//     // We'll move each lit bit from left matrix to right matrix step by step
    
//     // The path is from top-right of left matrix to bottom-left of right matrix diagonally.

//     // Loop for max steps: width + height - 1 = 15
//     for (int step = 0; step < 15; step++) {
//         for (int row = 0; row < 8; row++) {
//             int col = 7 - (step - row); // start at right side (col=7), move leftwards
            
//             if (col < 0 || col > 7) continue;

//             // Turn off sand grain in left matrix
//             left[row] &= ~(1 << col);

//             // Calculate corresponding column in right matrix where grain falls
//             int col_right = step - row;
//             if (col_right >= 0 && col_right < 8) {
//                 right[row] |= (1 << col_right);
//             }
//         }
//         display_matrices(left, right);
//         vTaskDelay(pdMS_TO_TICKS(delay_ms));
//     }
// }











#include "max7219_led.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include <string.h>

#define NUM_MATRICES 2
#define MATRIX_WIDTH 8
#define MATRIX_HEIGHT 8
#define DISPLAY_WIDTH (MATRIX_WIDTH * NUM_MATRICES)

#define PIN_NUM_MOSI  6
#define PIN_NUM_CLK   4
#define PIN_NUM_CS    7

static spi_device_handle_t spi;

static uint8_t matrix_buffer[NUM_MATRICES][8]; // Each byte = 1 row of 8 LEDs

static void max7219_send(uint8_t addr, uint8_t data) {
    uint8_t tx_data[2 * NUM_MATRICES];
    // For cascaded MAX7219, data must be sent for all matrices in order

    // Build data for all cascaded devices
    for (int i = 0; i < NUM_MATRICES; i++) {
        if (i == 0) {
            tx_data[2 * i] = addr;
            tx_data[2 * i + 1] = data;
        } else {
            // No-op for other devices, send 0
            tx_data[2 * i] = 0;
            tx_data[2 * i + 1] = 0;
        }
    }

    spi_transaction_t t = {
        .length = 16 * NUM_MATRICES,
        .tx_buffer = tx_data,
        .flags = 0,
    };

    spi_device_transmit(spi, &t);
}

// Write all registers to all matrices (for init and refresh)
static void max7219_send_all(uint8_t addr, uint8_t data) {
    uint8_t tx_data[2 * NUM_MATRICES];
    for (int i = 0; i < NUM_MATRICES; i++) {
        tx_data[2 * i] = addr;
        tx_data[2 * i + 1] = data;
    }
    spi_transaction_t t = {
        .length = 16 * NUM_MATRICES,
        .tx_buffer = tx_data,
        .flags = 0,
    };
    spi_device_transmit(spi, &t);
}

void max7219_init(void) {
    // Configure SPI bus
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1 * 1000 * 1000, // 1 MHz
        .mode = 0,
        .spics_io_num = PIN_NUM_CS,
        .queue_size = 1,
    };

    spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

    // Initialize MAX7219 registers for all cascaded matrices
    max7219_send_all(0x09, 0x00); // Decode mode: none
    max7219_send_all(0x0a, 0x0f); // Intensity: max (0x0f)
    max7219_send_all(0x0b, 0x07); // Scan limit: all digits (rows) 0-7
    max7219_send_all(0x0c, 0x01); // Shutdown register: normal operation
    max7219_send_all(0x0f, 0x00); // Display test: off

    max7219_clear();
}

void max7219_clear(void) {
    memset(matrix_buffer, 0, sizeof(matrix_buffer));
    for (int row = 0; row < 8; row++) {
        max7219_send_all(row + 1, 0x00);
    }
}

void max7219_set_pixel(int x, int y, bool on) {
    if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= MATRIX_HEIGHT) return;
    int matrix = x / MATRIX_WIDTH;
    int col = x % MATRIX_WIDTH;

    if (on)
        matrix_buffer[matrix][y] |= (1 << (7 - col));
    else
        matrix_buffer[matrix][y] &= ~(1 << (7 - col));
}

void max7219_update(void) {
    for (int row = 0; row < 8; row++) {
        uint8_t tx_data[2 * NUM_MATRICES];
        for (int m = 0; m < NUM_MATRICES; m++) {
            tx_data[2 * m] = row + 1;        // Register address
            tx_data[2 * m + 1] = matrix_buffer[m][row]; // Data byte (row data)
        }
        spi_transaction_t t = {
            .length = 16 * NUM_MATRICES,
            .tx_buffer = tx_data,
            .flags = 0,
        };
        spi_device_transmit(spi, &t);
    }
}
