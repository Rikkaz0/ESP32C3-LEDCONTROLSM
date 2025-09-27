#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_timer.h"

//--------------------------------------------------
// Cấu hình chung
//--------------------------------------------------
static const char *TAG = "LED_SYS";
static volatile bool auto_mode_active = false;

// GPIO LED RGB (ESP32-C3)
#define LED_RED_GPIO    5
#define LED_GREEN_GPIO  6
#define LED_BLUE_GPIO   7

// GPIO HC-SR04
#define TRIG_GPIO 2
#define ECHO_GPIO 3

typedef enum {
    LED_RED_CMD,
    LED_GREEN_CMD,
    LED_BLUE_CMD,
    LED_OFF_CMD,
    LED_AUTO_CMD
} led_cmd_t;

// Queue lưu lệnh
static QueueHandle_t led_cmd_queue;
static QueueHandle_t brightness_queue;

// Biến trạng thái LED
static char led_state[16] = "OFF";
static int brightness = 255;

// Biến khoảng cách (do task riêng cập nhật)
static volatile float current_distance = -1.0; // -1 => invalid

//--------------------------------------------------
// Hàm đo khoảng cách HC-SR04
// (chỉ gọi bởi distance_task để tránh xung đột TRIG/ECHO)
//--------------------------------------------------
float hcsr04_read_distance_cm(void) {
    // Tạo xung trigger 10us
    gpio_set_level(TRIG_GPIO, 0);
    esp_rom_delay_us(2);
    gpio_set_level(TRIG_GPIO, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_GPIO, 0);

    // Chờ Echo lên HIGH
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

//--------------------------------------------------
// Task điều khiển LED RGB
//--------------------------------------------------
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

//--------------------------------------------------
// Hàm phụ để set LED trực tiếp (không qua queue)
//--------------------------------------------------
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

//--------------------------------------------------
// Task LED AUTO (HC-SR04)
// SỬ DỤNG current_distance (do distance_task cập nhật)
//--------------------------------------------------
void led_auto_task(void *pvParameters) {
    led_cmd_t cmd;

    while (1) {
        if (xQueueReceive(led_cmd_queue, &cmd, portMAX_DELAY)) {
            if (cmd == LED_AUTO_CMD) {
                ESP_LOGI(TAG, "AUTO MODE START");
                auto_mode_active = true;

                while (auto_mode_active) {
                    float distance = current_distance; // dùng giá trị đã đo bởi distance_task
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

                    // Delay nhỏ, nhưng luôn kiểm tra cờ auto
                    for (int i = 0; i < 20; i++) { // kiểm tra mỗi 100ms, tổng 2s
                        vTaskDelay(pdMS_TO_TICKS(100));
                        if (!auto_mode_active) break; // thoát ngay khi có lệnh mới
                    }
                }

                ESP_LOGI(TAG, "AUTO MODE STOP");
            } else {
                // Nếu đang auto mà có lệnh khác → dừng ngay
                if (auto_mode_active) {
                    auto_mode_active = false;
                }
                // Gửi lệnh đó cho task control xử lý
                xQueueSend(led_cmd_queue, &cmd, 0);
            }
        }
    }
}

//--------------------------------------------------
// Task điều chỉnh độ sáng
//--------------------------------------------------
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

//--------------------------------------------------
// Task trạng thái LED (log)
//--------------------------------------------------
void led_status_task(void *pvParameters) {
    while (1) {
        ESP_LOGI(TAG, "LED STATUS: %s | Brightness: %d", led_state, brightness);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

//--------------------------------------------------
// Task đo khoảng cách định kỳ (riêng biệt)
// Cập nhật current_distance mỗi 2s
//--------------------------------------------------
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
        vTaskDelay(pdMS_TO_TICKS(2000));  // cập nhật mỗi 2 giây
    }
}

//--------------------------------------------------
// HTTP Handlers
//--------------------------------------------------
static esp_err_t root_get_handler(httpd_req_t *req) {
    const char *resp_str =
        "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>ESP32 LED Control</title>"
        "<style>"
        "body { font-family: Arial; text-align: center; background: #f0f0f0; }"
        ".btn { padding: 15px; margin: 5px; font-size: 18px; border-radius: 8px; }"
        ".red{background:#f44336;color:white;} .green{background:#4CAF50;color:white;} .blue{background:#2196F3;color:white;}"
        ".off{background:#555;color:white;} .auto{background:#FF9800;color:white;}"
        "</style></head><body>"
        "<h2>ESP32 RGB LED Control</h2>"
        "<button class='btn red' onclick=\"sendCmd('RED')\">RED</button>"
        "<button class='btn green' onclick=\"sendCmd('GREEN')\">GREEN</button>"
        "<button class='btn blue' onclick=\"sendCmd('BLUE')\">BLUE</button>"
        "<button class='btn off' onclick=\"sendCmd('OFF')\">OFF</button>"
        "<button class='btn auto' onclick=\"sendCmd('AUTO')\">AUTO</button><br>"
        "<input type='range' min='0' max='255' value='255' oninput=\"setBrightness(this.value)\">"
        "<div id='status'>LED Status: ...</div>"
        "<div id='distance'>Distance: ...</div>"
        "<script>"
        "function sendCmd(c){fetch('/led',{method:'POST',body:c});setTimeout(updateStatus,500);setTimeout(updateDistance,500);} "
        "function setBrightness(v){fetch('/brightness',{method:'POST',body:v});setTimeout(updateStatus,500);} "
        "function updateStatus(){fetch('/status').then(r=>r.json()).then(d=>{document.getElementById('status').innerText='LED: '+d.led+' | Brightness: '+d.brightness;});} "
        "function updateDistance(){fetch('/distance').then(r=>r.json()).then(d=>{ document.getElementById('distance').innerText = 'Distance: ' + (d.distance>=0 ? d.distance.toFixed(1) + ' cm' : 'N/A'); }); }"
        "setInterval(updateStatus,2000); setInterval(updateDistance,2000); updateStatus(); updateDistance();"
        "</script></body></html>";
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t status_get_handler(httpd_req_t *req) {
    char resp[160];
    snprintf(resp, sizeof(resp), "{\"led\":\"%s\",\"brightness\":%d}", led_state, brightness);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// New: distance GET handler
static esp_err_t distance_get_handler(httpd_req_t *req) {
    char resp[64];
    float d = current_distance;
    // If invalid, return -1.0 to indicate N/A on client
    snprintf(resp, sizeof(resp), "{\"distance\":%.1f}", d);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t led_post_handler(httpd_req_t *req) {
    char buf[32];
    int ret = httpd_req_recv(req, buf, sizeof(buf)-1);
    if (ret > 0) {
        buf[ret] = 0;
        if (strstr(buf, "RED")) {
            auto_mode_active = false; // dừng auto ngay
            led_cmd_t cmd = LED_RED_CMD;
            xQueueSend(led_cmd_queue, &cmd, portMAX_DELAY);
        } else if (strstr(buf, "GREEN")) {
            auto_mode_active = false;
            led_cmd_t cmd = LED_GREEN_CMD;
            xQueueSend(led_cmd_queue, &cmd, portMAX_DELAY);
        } else if (strstr(buf, "BLUE")) {
            auto_mode_active = false;
            led_cmd_t cmd = LED_BLUE_CMD;
            xQueueSend(led_cmd_queue, &cmd, portMAX_DELAY);
        } else if (strstr(buf, "OFF")) {
            auto_mode_active = false;
            led_cmd_t cmd = LED_OFF_CMD;
            xQueueSend(led_cmd_queue, &cmd, portMAX_DELAY);
        } else if (strstr(buf, "AUTO")) {
            led_cmd_t cmd = LED_AUTO_CMD;
            xQueueSend(led_cmd_queue, &cmd, portMAX_DELAY);
        }
    }
    httpd_resp_sendstr(req, "OK");
    return ESP_OK;
}

static esp_err_t brightness_post_handler(httpd_req_t *req) {
    char buf[16];
    int ret = httpd_req_recv(req, buf, sizeof(buf)-1);
    if (ret > 0) {
        buf[ret] = 0;
        int value = atoi(buf);
        xQueueSend(brightness_queue, &value, portMAX_DELAY);
    }
    httpd_resp_sendstr(req, "OK");
    return ESP_OK;
}

static httpd_handle_t start_webserver(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_uri_t root_uri = { .uri="/", .method=HTTP_GET, .handler=root_get_handler };
        httpd_register_uri_handler(server, &root_uri);

        httpd_uri_t status_uri = { .uri="/status", .method=HTTP_GET, .handler=status_get_handler };
        httpd_register_uri_handler(server, &status_uri);

        // register new /distance endpoint
        httpd_uri_t distance_uri = { .uri="/distance", .method=HTTP_GET, .handler=distance_get_handler };
        httpd_register_uri_handler(server, &distance_uri);

        httpd_uri_t led_uri = { .uri="/led", .method=HTTP_POST, .handler=led_post_handler };
        httpd_register_uri_handler(server, &led_uri);

        httpd_uri_t brightness_uri = { .uri="/brightness", .method=HTTP_POST, .handler=brightness_post_handler };
        httpd_register_uri_handler(server, &brightness_uri);
    }
    return server;
}

//--------------------------------------------------
// Wi-Fi AP mode
//--------------------------------------------------
static void wifi_init_softap(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = "ESP32_LED",
            .ssid_len = strlen("ESP32_LED"),
            .channel = 1,
            .password = "12345678",
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };
    if (strlen("12345678") == 0) wifi_config.ap.authmode = WIFI_AUTH_OPEN;

    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    esp_wifi_start();

    ESP_LOGI(TAG, "Wi-Fi AP started. SSID: ESP32_LED, PASS: 12345678");
}

//--------------------------------------------------
// Main
//--------------------------------------------------
void app_main(void) {
    // NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    // Cấu hình GPIO HC-SR04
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

    // PWM cho LED RGB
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

    // Queue + Tasks
    led_cmd_queue = xQueueCreate(10, sizeof(led_cmd_t));
    brightness_queue = xQueueCreate(10, sizeof(int));

    xTaskCreate(led_control_task, "led_control_task", 4096, NULL, 5, NULL);
    xTaskCreate(led_auto_task, "led_auto_task", 4096, NULL, 5, NULL);
    xTaskCreate(led_brightness_task, "led_brightness_task", 4096, NULL, 5, NULL);
    xTaskCreate(led_status_task, "led_status_task", 4096, NULL, 5, NULL);

    // NEW: distance task (riêng)
    xTaskCreate(distance_task, "distance_task", 4096, NULL, 5, NULL);

    // Wi-Fi + Web
    wifi_init_softap();
    start_webserver();
}
