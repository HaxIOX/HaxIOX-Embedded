idf_component_register(SRCS "uart2_rx.c" "main.c" "uart_handler.c" "wifi_sniffer.c" "dji_model.c" "buzzer.c"
                    PRIV_REQUIRES driver esp_event esp_wifi nvs_flash  esp_timer esp_netif json
                    INCLUDE_DIRS "")
