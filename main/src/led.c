#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"

#include "led.h"
#include "config.h"
#include "globals.h"

void set_led_direct(const char *color) {
    if (strcmp(color, "RED") == 0) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, brightness);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);
        strcpy(led_state, "RED");
        ESP_LOGI(TAG, "LED RED");
    } else if (strcmp(color, "GREEN") == 0) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, brightness);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);
        strcpy(led_state, "GREEN");
        ESP_LOGI(TAG, "LED GREEN");
    } else if (strcmp(color, "BLUE") == 0) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, brightness);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);
        strcpy(led_state, "BLUE");
        ESP_LOGI(TAG, "LED BLUE");
    } else {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);
        strcpy(led_state, "OFF");
        ESP_LOGI(TAG, "LED OFF");
    }
}

void led_control_task(void *pvParameters) {
    led_cmd_t cmd;
    while (1) {
        if (xQueueReceive(led_cmd_queue, &cmd, portMAX_DELAY)) {
            switch (cmd) {
                case LED_RED_CMD:
                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, brightness);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);

                    strcpy(led_state, "RED");
                    ESP_LOGI(TAG, "LED RED");
                    break;

                case LED_GREEN_CMD:
                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, brightness);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);

                    strcpy(led_state, "GREEN");
                    ESP_LOGI(TAG, "LED GREEN");
                    break;

                case LED_BLUE_CMD:
                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, brightness);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);

                    strcpy(led_state, "BLUE");
                    ESP_LOGI(TAG, "LED BLUE");
                    break;

                case LED_OFF_CMD:
                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);

                    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
                    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);

                    strcpy(led_state, "OFF");
                    ESP_LOGI(TAG, "LED OFF");
                    break;

                default:
                    break;
            }
        }
    }
}

void led_auto_task(void *pvParameters) {
    led_cmd_t cmd;

    while (1) {
        if (xQueueReceive(led_cmd_queue, &cmd, portMAX_DELAY)) {
            if (cmd == LED_AUTO_CMD) {
                ESP_LOGI(TAG, "AUTO MODE START");
                auto_mode_active = true;

                while (auto_mode_active) {
                    float distance = current_distance;
                    ESP_LOGI(TAG, "AUTO MODE - current_distance: %.1f cm", distance);

                    if (distance > 0) {
                        if (distance < 20) {
                            set_led_direct("RED");
                        } else if (distance < 40) {
                            set_led_direct("BLUE");
                        } else {
                            set_led_direct("GREEN");
                        }
                    } else {
                        ESP_LOGW(TAG, "AUTO MODE - invalid distance, skip LED update");
                    }

                    for (int i = 0; i < 20; i++) {
                        vTaskDelay(pdMS_TO_TICKS(100));
                        if (!auto_mode_active) break;
                    }
                }

                ESP_LOGI(TAG, "AUTO MODE STOP");
            } else {
                if (auto_mode_active) {
                    auto_mode_active = false;
                }
                xQueueSend(led_cmd_queue, &cmd, 0);
            }
        }
    }
}

void led_brightness_task(void *pvParameters) {
    int new_brightness;
    while (1) {
        if (xQueueReceive(brightness_queue, &new_brightness, portMAX_DELAY)) {
            if (new_brightness >= 0 && new_brightness <= 255) {
                brightness = new_brightness;
                ESP_LOGI(TAG, "Brightness set to %d", brightness);
                if (strcmp(led_state, "RED") == 0) {
                    led_cmd_t cmd = LED_RED_CMD;
                    xQueueSend(led_cmd_queue, &cmd, 0);
                } else if (strcmp(led_state, "GREEN") == 0) {
                    led_cmd_t cmd = LED_GREEN_CMD;
                    xQueueSend(led_cmd_queue, &cmd, 0);
                } else if (strcmp(led_state, "BLUE") == 0) {
                    led_cmd_t cmd = LED_BLUE_CMD;
                    xQueueSend(led_cmd_queue, &cmd, 0);
                }
            }
        }
    }
}

void led_status_task(void *pvParameters) {
    while (1) {
        ESP_LOGI(TAG, "LED STATUS: %s | Brightness: %d", led_state, brightness);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void led_init(void) {
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel[3] = {
        { .gpio_num = LED_RED_GPIO, .speed_mode=LEDC_LOW_SPEED_MODE, .channel=LEDC_CHANNEL_0, .timer_sel=LEDC_TIMER_0, .duty=0, .hpoint=0 },
        { .gpio_num = LED_GREEN_GPIO, .speed_mode=LEDC_LOW_SPEED_MODE, .channel=LEDC_CHANNEL_1, .timer_sel=LEDC_TIMER_0, .duty=0, .hpoint=0 },
        { .gpio_num = LED_BLUE_GPIO, .speed_mode=LEDC_LOW_SPEED_MODE, .channel=LEDC_CHANNEL_2, .timer_sel=LEDC_TIMER_0, .duty=0, .hpoint=0 }
    };
    for (int i=0;i<3;i++) ledc_channel_config(&ledc_channel[i]);
}