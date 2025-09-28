#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_server.h"

#include "webserver.h"
#include "globals.h"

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