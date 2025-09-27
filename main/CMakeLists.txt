idf_component_register(SRCS "ledc_basic_example_main.c"
                    PRIV_REQUIRES esp_driver_ledc esp_driver_gpio esp_timer esp_wifi nvs_flash esp_http_server esp_netif dht
                    INCLUDE_DIRS ".")
