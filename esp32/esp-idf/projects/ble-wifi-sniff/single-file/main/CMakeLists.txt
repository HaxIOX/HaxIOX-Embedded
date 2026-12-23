idf_component_register(SRCS "hello_world_main.c"
                    PRIV_REQUIRES PRIV_REQUIRES driver esp_event esp_wifi nvs_flash esp_netif json
                    INCLUDE_DIRS "")
