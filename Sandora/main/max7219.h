#ifndef MAX7219_H
#define MAX7219_H

#include <stdint.h>
#include <stdbool.h>

#define MAX7219_MOSI_PIN 6
#define MAX7219_CLK_PIN 4
#define MAX7219_CS_PIN 7

#define MAX7219_NUM_DEVICES 2  // two chained 8x8 matrices

void max7219_init(void);
void max7219_shutdown(bool enable);  // enable or disable display
void max7219_set_intensity(uint8_t intensity);
void max7219_clear(uint8_t device);
void max7219_set_led(uint8_t device, uint8_t x, uint8_t y, bool state);
bool max7219_get_led(uint8_t device, uint8_t x, uint8_t y);

#endif // MAX7219_H
