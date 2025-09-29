#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_server.h"

#include "webserver.h"
#include "globals.h"

static esp_err_t root_get_handler(httpd_req_t *req) {
    const char *resp_str =
        "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>ESP32 LED Control</title>"
        "<style>"
        "*{margin:0;padding:0;box-sizing:border-box;}"
        "body{font-family:'Segoe UI',Arial,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);min-height:100vh;display:flex;align-items:center;justify-content:center;padding:20px;}"
        ".container{background:rgba(255,255,255,0.95);border-radius:20px;padding:40px;box-shadow:0 20px 60px rgba(0,0,0,0.3);max-width:500px;width:100%;backdrop-filter:blur(10px);}"
        "h2{color:#333;margin-bottom:30px;font-size:28px;text-align:center;}"
        ".btn-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(100px,1fr));gap:12px;margin-bottom:30px;}"
        ".btn{padding:18px;font-size:16px;font-weight:600;border:none;border-radius:12px;cursor:pointer;transition:all 0.3s ease;box-shadow:0 4px 15px rgba(0,0,0,0.2);text-transform:uppercase;letter-spacing:1px;}"
        ".btn:hover{transform:translateY(-3px);box-shadow:0 6px 20px rgba(0,0,0,0.3);}"
        ".btn:active{transform:translateY(-1px);}"
        ".red{background:linear-gradient(135deg,#f093fb 0%,#f5576c 100%);color:white;}"
        ".green{background:linear-gradient(135deg,#43e97b 0%,#38f9d7 100%);color:white;}"
        ".blue{background:linear-gradient(135deg,#4facfe 0%,#00f2fe 100%);color:white;}"
        ".off{background:linear-gradient(135deg,#757F9A 0%,#D7DDE8 100%);color:#333;}"
        ".auto{background:linear-gradient(135deg,#fa709a 0%,#fee140 100%);color:white;}"
        ".slider-container{margin:30px 0;padding:20px;background:#f8f9fa;border-radius:12px;}"
        ".slider-label{color:#555;font-size:14px;font-weight:600;margin-bottom:10px;text-align:center;}"
        "input[type='range']{width:100%;height:8px;border-radius:5px;background:#ddd;outline:none;-webkit-appearance:none;}"
        "input[type='range']::-webkit-slider-thumb{-webkit-appearance:none;appearance:none;width:24px;height:24px;border-radius:50%;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);cursor:pointer;box-shadow:0 2px 8px rgba(0,0,0,0.3);}"
        "input[type='range']::-moz-range-thumb{width:24px;height:24px;border-radius:50%;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);cursor:pointer;box-shadow:0 2px 8px rgba(0,0,0,0.3);border:none;}"
        ".status-box{background:linear-gradient(135deg,#f5f7fa 0%,#c3cfe2 100%);padding:20px;border-radius:12px;margin-top:20px;}"
        ".status-item{padding:12px;margin:8px 0;background:white;border-radius:8px;color:#333;font-weight:500;box-shadow:0 2px 10px rgba(0,0,0,0.1);text-align:center;}"
        ".pulse{animation:pulse 2s infinite;}"
        "@keyframes pulse{0%,100%{opacity:1;}50%{opacity:0.7;}}"
        "</style></head><body>"
        "<div class='container'>"
        "<h2>🎨 ESP32 RGB LED Control</h2>"
        "<div class='btn-grid'>"
        "<button class='btn red' onclick=\"sendCmd('RED')\">🔴 Red</button>"
        "<button class='btn green' onclick=\"sendCmd('GREEN')\">🟢 Green</button>"
        "<button class='btn blue' onclick=\"sendCmd('BLUE')\">🔵 Blue</button>"
        "<button class='btn off' onclick=\"sendCmd('OFF')\">⚫ Off</button>"
        "<button class='btn auto' onclick=\"sendCmd('AUTO')\">✨ Auto</button>"
        "</div>"
        "<div class='slider-container'>"
        "<div class='slider-label'>💡 Brightness Control</div>"
        "<input type='range' min='0' max='255' value='255' oninput=\"setBrightness(this.value)\">"
        "</div>"
        "<div class='status-box'>"
        "<div class='status-item pulse' id='status'>LED Status: Loading...</div>"
        "<div class='status-item pulse' id='distance'>Distance: Loading...</div>"
        "</div>"
        "</div>"
        "<script>"
        "function sendCmd(c){fetch('/led',{method:'POST',body:c});setTimeout(updateStatus,300);setTimeout(updateDistance,300);} "
        "function setBrightness(v){fetch('/brightness',{method:'POST',body:v});setTimeout(updateStatus,300);} "
        "function updateStatus(){fetch('/status').then(r=>r.json()).then(d=>{document.getElementById('status').innerText='LED: '+d.led+' | Brightness: '+d.brightness;}).catch(e=>{});} "
        "function updateDistance(){fetch('/distance').then(r=>r.json()).then(d=>{document.getElementById('distance').innerText='Distance: '+(d.distance>=0?d.distance.toFixed(1)+' cm':'N/A');}).catch(e=>{});} "
        "setInterval(updateStatus,2000);setInterval(updateDistance,2000);updateStatus();updateDistance();"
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

static esp_err_t distance_get_handler(httpd_req_t *req) {
    char resp[64];
    float d = current_distance;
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

httpd_handle_t start_webserver(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_uri_t root_uri = { .uri="/", .method=HTTP_GET, .handler=root_get_handler };
        httpd_register_uri_handler(server, &root_uri);

        httpd_uri_t status_uri = { .uri="/status", .method=HTTP_GET, .handler=status_get_handler };
        httpd_register_uri_handler(server, &status_uri);

        httpd_uri_t distance_uri = { .uri="/distance", .method=HTTP_GET, .handler=distance_get_handler };
        httpd_register_uri_handler(server, &distance_uri);

        httpd_uri_t led_uri = { .uri="/led", .method=HTTP_POST, .handler=led_post_handler };
        httpd_register_uri_handler(server, &led_uri);

        httpd_uri_t brightness_uri = { .uri="/brightness", .method=HTTP_POST, .handler=brightness_post_handler };
        httpd_register_uri_handler(server, &brightness_uri);
    }
    return server;
}