#ifndef GLOBALS_H
#define GLOBALS_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

extern const char *TAG;
extern volatile bool auto_mode_active;

extern QueueHandle_t led_cmd_queue;
extern QueueHandle_t brightness_queue;

extern char led_state[16];
extern int brightness;

extern volatile float current_distance;

typedef enum {
    LED_RED_CMD,
    LED_GREEN_CMD,
    LED_BLUE_CMD,
    LED_OFF_CMD,
    LED_AUTO_CMD
} led_cmd_t;

#endif // GLOBALS_H