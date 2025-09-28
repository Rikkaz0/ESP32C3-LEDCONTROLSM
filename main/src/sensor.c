#include <stdio.h>
#include "esp_log.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "sensor.h"
#include "config.h"
#include "globals.h"

float hcsr04_read_distance_cm(void) {
    gpio_set_level(TRIG_GPIO, 0);
    esp_rom_delay_us(2);
    gpio_set_level(TRIG_GPIO, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_GPIO, 0);

    int64_t start_time = esp_timer_get_time();
    while (gpio_get_level(ECHO_GPIO) == 0) {
        if ((esp_timer_get_time() - start_time) > 1000000) return -1; // timeout
    }
    int64_t echo_start = esp_timer_get_time();

    // Chờ Echo xuống LOW
    while (gpio_get_level(ECHO_GPIO) == 1) {
        if ((esp_timer_get_time() - echo_start) > 1000000) return -1; // timeout
    }
    int64_t echo_end = esp_timer_get_time();

    // Tính toán khoảng cách
    int64_t duration = echo_end - echo_start; // µs
    float distance_cm = duration / 58.0;
    return distance_cm;
}

void distance_task(void *pvParameters) {
    while (1) {
        float distance = hcsr04_read_distance_cm();
        if (distance > 0) {
            current_distance = distance;
            ESP_LOGI(TAG, "Distance update: %.1f cm", current_distance);
        } else {
            current_distance = -1.0;
            ESP_LOGW(TAG, "Distance read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void sensor_init(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << TRIG_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = 0,
        .pull_down_en = 0,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    io_conf.pin_bit_mask = (1ULL << ECHO_GPIO);
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = 0;
    gpio_config(&io_conf);
}