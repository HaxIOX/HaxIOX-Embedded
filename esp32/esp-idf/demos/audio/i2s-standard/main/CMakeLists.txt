idf_component_register(SRCS "i2s_std_example_main.c"
                    PRIV_REQUIRES esp_driver_i2s esp_driver_gpio esp_wifi esp_http_client nvs_flash spiffs
                    INCLUDE_DIRS ".")
