#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define NEOPIXEL_GPIO   4
#define LED_BRIGHTNESS  30

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_t;

#define SCALE(x) ((x * LED_BRIGHTNESS) / 255)

#define COLOR_RED     (rgb_t){SCALE(255), SCALE(191),   SCALE(0)}
#define COLOR_GREEN   (rgb_t){SCALE(0),   SCALE(180), SCALE(0)}
#define COLOR_BLUE    (rgb_t){SCALE(255),   SCALE(140),   SCALE(0)}

void configure_led(void);
void set_led_color(rgb_t color);

#ifdef __cplusplus
}
#endif