#ifndef LED_H
#define LED_H

#include "globals.h"

void set_led_direct(const char *color);

void led_control_task(void *pvParameters);
void led_auto_task(void *pvParameters);
void led_brightness_task(void *pvParameters);
void led_status_task(void *pvParameters);

void led_init(void);

#endif // LED_H