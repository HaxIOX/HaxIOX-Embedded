idf_component_register(
    SRCS  "pwr.c" "spi_mas.c" "mqtt.c" "main.c" "imu.c" "gm_502b.c" "eg800k.c" "ble_scanner.c" "wifi_scanner.c" "config_manager.c" "alert_manager.c" 
    INCLUDE_DIRS "."
    REQUIRES 
        driver
        freertos
        log
        esp_system
        esp_event
        nvs_flash
        esp_netif
        lwip
        mqtt
        esp_wifi
        json
        protocol_examples_common
        esp_adc
        bt 
)
