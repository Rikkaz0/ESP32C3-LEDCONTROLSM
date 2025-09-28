#include "globals.h"

const char *TAG = "LED_SYS";
volatile bool auto_mode_active = false;

QueueHandle_t led_cmd_queue;
QueueHandle_t brightness_queue;

char led_state[16] = "OFF";
int brightness = 255;

volatile float current_distance = -1.0; // -1 => invalid