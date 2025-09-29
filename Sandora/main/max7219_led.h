// // #ifndef MAX7219_LED_H
// // #define MAX7219_LED_H

// // void max7219_init(void);
// // void max7219_display_hourglass(void);
// // void max7219_animate_hourglass_sand(int delay_ms);

// // #endif


// #ifndef MAX7219_LED_H
// #define MAX7219_LED_H

// void max7219_init(void);
// void max7219_hourglass_sand_animation(int delay_ms);

// #endif








#ifndef MAX7219_LED_H
#define MAX7219_LED_H

#include <stdbool.h>

void max7219_init(void);
void max7219_clear(void);
void max7219_set_pixel(int x, int y, bool on);
void max7219_update(void);

#endif // MAX7219_LED_H
