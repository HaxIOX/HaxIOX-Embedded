idf_component_register(SRCS "lvgl_ui.c" "spi_lcd_touch_example_main.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES nvs_flash esp_psram esp_http_server esp_timer  esp_lcd  esp_camera lvgl  fatfs spiffs
                       )
