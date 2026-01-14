idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES "esp_system" "benchmark" "psychrolib" "logs" "freertos" "spi" "max6675" "wifi_manager" "http_server" "sd_card_manager" "DHT_manager"
                    )