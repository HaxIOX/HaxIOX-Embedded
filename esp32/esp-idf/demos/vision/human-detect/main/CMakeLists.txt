idf_component_register(SRCS "main.cpp" "who_human_face_detection.cpp" "who_ai_utils.cpp" "esp32_s3_szp.c"
                        PRIV_INCLUDE_DIRS .
                        PRIV_REQUIRES nvs_flash esp_psram esp_http_server esp_timer  esp_lcd esp-dl) 
