idf_component_register(SRCS "http_server.c"
                    INCLUDE_DIRS "include"
                    REQUIRES "logs" "esp_http_server" "sd_card_manager" "json"
                    )
