#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "globals.h"
#include "config.h"
#include "sensor.h"
#include "led.h"
#include "webserver.h"
#include "wifi.h"

void app_main(void) {
    // NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    // Init sensor GPIOs
    sensor_init();

    // Init LED PWM
    led_init();

    // Queues
    led_cmd_queue = xQueueCreate(10, sizeof(led_cmd_t));
    brightness_queue = xQueueCreate(10, sizeof(int));

    // Tasks
    xTaskCreate(led_control_task, "led_control_task", 4096, NULL, 5, NULL);
    xTaskCreate(led_auto_task, "led_auto_task", 4096, NULL, 5, NULL);
    xTaskCreate(led_brightness_task, "led_brightness_task", 4096, NULL, 4, NULL);
    xTaskCreate(led_status_task, "led_status_task", 4096, NULL, 3, NULL);
    xTaskCreate(distance_task, "distance_task", 4096, NULL, 3, NULL);

    // Wi-Fi + Web
    wifi_init_softap();
    start_webserver();
}