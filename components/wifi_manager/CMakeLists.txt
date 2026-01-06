idf_component_register(SRCS "wifi_manager.c"
                    INCLUDE_DIRS "include"
                    REQUIRES "logs" "esp_event" "esp_wifi" "nvs_flash"
                    )
