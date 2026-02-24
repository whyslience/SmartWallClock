idf_component_register(SRCS "weather.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_http_client json ui esp_event esp_netif)
