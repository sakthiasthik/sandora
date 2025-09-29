// // // // #include "freertos/FreeRTOS.h"
// // // // #include "freertos/task.h"
// // // // #include "max7219_led.h"

// // // // void app_main(void) {
// // // //     max7219_init();
// // // //     max7219_display_hourglass();

// // // //     while (1) {
// // // //         vTaskDelay(pdMS_TO_TICKS(1000)); // Just keep running
// // // //     }
// // // // }


// // // #include "freertos/FreeRTOS.h"
// // // #include "freertos/task.h"
// // // #include "max7219_led.h"

// // // void app_main(void) {
// // //     max7219_init();

// // //     while (1) {
// // //         max7219_animate_hourglass_sand(300); // 300ms delay between animation steps
// // //     }
// // // }





// // #include "freertos/FreeRTOS.h"
// // #include "freertos/task.h"
// // #include "max7219_led.h"

// // void app_main(void) {
// //     max7219_init();

// //     while (1) {
// //         max7219_hourglass_sand_animation(200);
// //         vTaskDelay(pdMS_TO_TICKS(1000)); // Pause 1 second before repeating
// //     }
// // }








// #include <stdio.h>
// #include <stdbool.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "max7219_led.h"

// #define MATRIX_WIDTH 8
// #define NUM_MATRICES 2
// #define DISPLAY_WIDTH (MATRIX_WIDTH * NUM_MATRICES)
// #define DISPLAY_HEIGHT 8

// static bool matrix_buffer[DISPLAY_WIDTH][DISPLAY_HEIGHT];

// static void set_pixel_buffer(int x, int y, bool on) {
//     if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) return;
//     matrix_buffer[x][y] = on;
// }

// static bool get_pixel_buffer(int x, int y) {
//     if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) return false;
//     return matrix_buffer[x][y];
// }

// static void fill_left_matrix() {
//     for (int y = 0; y < DISPLAY_HEIGHT; y++) {
//         for (int x = 0; x < MATRIX_WIDTH; x++) {
//             set_pixel_buffer(x, y, true);
//         }
//     }
//     for (int y = 0; y < DISPLAY_HEIGHT; y++) {
//         for (int x = MATRIX_WIDTH; x < DISPLAY_WIDTH; x++) {
//             set_pixel_buffer(x, y, false);
//         }
//     }
// }

// static void update_sand() {
//     for (int y = DISPLAY_HEIGHT - 2; y >= 0; y--) {
//         for (int x = 0; x < DISPLAY_WIDTH; x++) {
//             if (get_pixel_buffer(x, y)) {
//                 // Try down-right
//                 if (!get_pixel_buffer(x + 1, y + 1)) {
//                     set_pixel_buffer(x, y, false);
//                     set_pixel_buffer(x + 1, y + 1, true);
//                 }
//                 // Try straight down
//                 else if (!get_pixel_buffer(x, y + 1)) {
//                     set_pixel_buffer(x, y, false);
//                     set_pixel_buffer(x, y + 1, true);
//                 }
//                 // Try down-left
//                 else if (!get_pixel_buffer(x - 1, y + 1)) {
//                     set_pixel_buffer(x, y, false);
//                     set_pixel_buffer(x - 1, y + 1, true);
//                 }
//             }
//         }
//     }
// }

// static void refresh_display() {
//     max7219_clear();
//     for (int y = 0; y < DISPLAY_HEIGHT; y++) {
//         for (int x = 0; x < DISPLAY_WIDTH; x++) {
//             max7219_set_pixel(x, y, matrix_buffer[x][y]);
//         }
//     }
//     max7219_update();
// }

// void app_main(void)
// {
//     max7219_init();

//     fill_left_matrix();
//     refresh_display();

//     while (1) {
//         update_sand();
//         refresh_display();
//         vTaskDelay(pdMS_TO_TICKS(150));
//     }
// }







#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "mpu6050.h"
#include "max7219.h"

#define ACC_THRESHOLD_LOW   -25
#define ACC_THRESHOLD_HIGH   25

#define MODE_HOURGLASS   0
#define MODE_SETMINUTES  1
#define MODE_SETHOURS    2

static const char *TAG = "Hourglass";

static int mode = MODE_HOURGLASS;
static uint8_t delayHours = 0;
static uint8_t delayMinutes = 1;

static int gravity = 0;  // will be one of 0, 90, 180, 270

// buffer for two devices: device 0, device 1
// we consider MATRIX_A = device 1, MATRIX_B = device 0
#define MATRIX_A 1
#define MATRIX_B 0

// Rotation offset (if needed)
#define ROTATION_OFFSET 90

// Function prototypes
void fill_device(uint8_t dev, int maxcount);
bool move_particle_on_device(uint8_t dev, uint8_t x, uint8_t y);
bool update_matrix(void);
bool drop_particle(void);
void reset_time(void);
int get_gravity(void);
uint8_t get_top_matrix(void);
uint8_t get_bottom_matrix(void);
int count_particles(uint8_t dev);
void alarm_action(void);

// Delay between particle drops in seconds
long getDelayDrop(void)
{
    return (long)delayMinutes + (long)delayHours * 60;
}

// Helpers:

static void get_down(uint8_t x, uint8_t y, uint8_t *nx, uint8_t *ny)
{
    *nx = x - 1;
    *ny = y + 1;
}

static void get_left(uint8_t x, uint8_t y, uint8_t *nx, uint8_t *ny)
{
    *nx = x - 1;
    *ny = y;
}

static void get_right(uint8_t x, uint8_t y, uint8_t *nx, uint8_t *ny)
{
    *nx = x;
    *ny = y + 1;
}

static bool can_go_left(uint8_t dev, uint8_t x, uint8_t y)
{
    if (x == 0) return false;
    return !max7219_get_led(dev, x-1, y);
}

static bool can_go_right(uint8_t dev, uint8_t x, uint8_t y)
{
    if (y == 7) return false;
    return !max7219_get_led(dev, x, y+1);
}

static bool can_go_down(uint8_t dev, uint8_t x, uint8_t y)
{
    if (y == 7 || x == 0) return false;
    if (!can_go_left(dev, x, y)) return false;
    if (!can_go_right(dev, x, y)) return false;
    uint8_t nx, ny;
    get_down(x,y,&nx,&ny);
    return !max7219_get_led(dev, nx, ny);
}

static void go_down(uint8_t dev, uint8_t x, uint8_t y)
{
    max7219_set_led(dev, x, y, false);
    uint8_t nx, ny;
    get_down(x,y, &nx, &ny);
    max7219_set_led(dev, nx, ny, true);
}

static void go_left(uint8_t dev, uint8_t x, uint8_t y)
{
    max7219_set_led(dev, x, y, false);
    uint8_t nx, ny;
    get_left(x,y, &nx, &ny);
    max7219_set_led(dev, nx, ny, true);
}

static void go_right(uint8_t dev, uint8_t x, uint8_t y)
{
    max7219_set_led(dev, x, y, false);
    uint8_t nx, ny;
    get_right(x,y, &nx, &ny);
    max7219_set_led(dev, nx, ny, true);
}

int count_particles(uint8_t dev)
{
    int c = 0;
    for (uint8_t y = 0; y < 8; y++) {
        for (uint8_t x = 0; x < 8; x++) {
            if (max7219_get_led(dev, x, y)) c++;
        }
    }
    return c;
}

void fill_device(uint8_t dev, int maxcount)
{
    // fill from top‑left slices as per Arduino code
    int n = 8;
    int count = 0;
    for (int slice = 0; slice < 2*n - 1; slice++) {
        int z = (slice < n) ? 0 : slice - n + 1;
        for (int j = z; j <= slice - z; j++) {
            int y = 7 - j;
            int x = slice - j;
            count++;
            bool on = (count <= maxcount);
            max7219_set_led(dev, x, y, on);
        }
    }
}

bool move_particle_on_device(uint8_t dev, uint8_t x, uint8_t y)
{
    if (!max7219_get_led(dev, x, y)) {
        return false;
    }
    bool cl = can_go_left(dev, x, y);
    bool cr = can_go_right(dev, x, y);

    if (!cl && !cr) {
        return false;
    }

    bool cd = can_go_down(dev, x, y);

    if (cd) {
        go_down(dev, x, y);
    } else if (cl && !cr) {
        go_left(dev, x, y);
    } else if (cr && !cl) {
        go_right(dev, x, y);
    } else {
        // both possible
        if (rand() & 1) go_left(dev, x, y);
        else go_right(dev, x, y);
    }
    return true;
}

bool update_matrix(void)
{
    bool somethingMoved = false;
    int n = 8;
    for (int slice = 0; slice < 2*n - 1; slice++) {
        bool direction = (rand() & 1);
        int z = (slice < n) ? 0 : slice - n + 1;
        for (int j = z; j <= slice - z; j++) {
            uint8_t y, x;
            if (direction) {
                y = 7 - j;
                x = slice - j;
            } else {
                y = 7 - (slice - j);
                x = j;
            }
            if (move_particle_on_device(MATRIX_B, x, y)) somethingMoved = true;
            if (move_particle_on_device(MATRIX_A, x, y)) somethingMoved = true;
        }
    }
    return somethingMoved;
}

bool drop_particle(void)
{
    static int64_t last_drop_time = 0;
    int64_t now_ms = esp_timer_get_time() / 1000;
    if (now_ms - last_drop_time >= getDelayDrop() * 1000) {
        last_drop_time = now_ms;

        // check special gravity cases
        if (gravity == 0 || gravity == 180) {
            bool a = max7219_get_led(MATRIX_A, 0, 0);
            bool b = max7219_get_led(MATRIX_B, 7, 7);
            if ((a && !b) || (!a && b)) {
                // invert those two
                // invert raw
                max7219_set_led(MATRIX_A, 0, 0, !a);
                max7219_set_led(MATRIX_B, 7, 7, !b);
                // For sound: if you have a buzzer, you’d toggle here
                return true;
            }
        }
    }
    return false;
}

void reset_time(void)
{
    // clear both
    max7219_clear(MATRIX_A);
    max7219_clear(MATRIX_B);
    // fill top matrix completely (60 particles)
    fill_device(get_top_matrix(), 60);
    // delay for drop
    vTaskDelay(pdMS_TO_TICKS(getDelayDrop() * 1000));
}

int get_gravity(void)
{
    mpu6050_angles_t a;
    if (!mpu6050_get_angles(&a)) {
        ESP_LOGW(TAG, "Failed to get angles");
        // fallback
        return 90;
    }
    int x = (int) a.angle_x;
    int y = (int) a.angle_y;

    if (y < ACC_THRESHOLD_LOW) {
        return 90;
    }
    if (x > ACC_THRESHOLD_HIGH) {
        return 0;
    }
    if (y > ACC_THRESHOLD_HIGH) {
        return 270;
    }
    if (x < ACC_THRESHOLD_LOW) {
        return 180;
    }
    // default
    return 90;
}

uint8_t get_top_matrix(void)
{
    return (get_gravity() == 90) ? MATRIX_A : MATRIX_B;
}

uint8_t get_bottom_matrix(void)
{
    return (get_gravity() != 90) ? MATRIX_A : MATRIX_B;
}

void alarm_action(void)
{
    // placeholder: you can toggle a GPIO or buzzer
    ESP_LOGI(TAG, "ALARM: bottom matrix full ‑ everything dropped");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting hourglass app");

    // initialize drivers
    if (!mpu6050_init()) {
        ESP_LOGE(TAG, "MPU6050 init failed");
        while (1) { vTaskDelay(pdMS_TO_TICKS(1000)); }
    }
    max7219_init();

    // seed random generator
    srand((unsigned) esp_timer_get_time());

    // initial reset
    reset_time();

    while (1) {
        // read gravity
        gravity = get_gravity();
        // Here you might adjust rotation of display if your hardware supports it
        // For MAX7219, no hardware rotation; would have to map coordinates

        if (mode == MODE_HOURGLASS) {
            bool moved = update_matrix();
            bool dropped = drop_particle();
            if (!moved && !dropped && (count_particles(get_top_matrix()) == 0)) {
                // all particles have moved
                alarm_action();
                // wait a bit, then reset
                vTaskDelay(pdMS_TO_TICKS(2000));
                reset_time();
            }
        }
        // else if modes MODE_SETMINUTES or MODE_SETHOURS, you can implement logic to increment delayMinutes or delayHours via buttons/encoder

        vTaskDelay(pdMS_TO_TICKS(100));  // equivalent of Arduino DELAY_FRAME
    }
}
