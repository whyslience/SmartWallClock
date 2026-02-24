idf_component_register(SRCS "main.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES nvs_flash esp_netif esp_http_client esp_wifi esp_event esp_lcd esp_lvgl_port lvgl ui weather lunar time_sync)
