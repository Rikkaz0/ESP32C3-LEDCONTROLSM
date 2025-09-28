# idf_component_register(SRCS "main.c"
#                     PRIV_REQUIRES esp_driver_ledc esp_driver_gpio esp_timer esp_wifi nvs_flash esp_http_server esp_netif dht
#                     INCLUDE_DIRS ".")
idf_component_register(
    SRCS "src/globals.c" "src/led.c" "src/wifi.c" "src/webserver.c" "src/sensor.c" "main.c"
    INCLUDE_DIRS "include"
)