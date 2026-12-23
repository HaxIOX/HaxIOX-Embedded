idf_component_register(SRCS "main.c"
                    PRIV_REQUIRES PRIV_REQUIRES driver esp_event esp_wifi nvs_flash esp_netif json
                    esp_http_client app_update esp_https_ota
                                  esp_netif mbedtls nvs_flash esp_wifi esp_psram
                                  driver esp_timer
                    INCLUDE_DIRS "")
