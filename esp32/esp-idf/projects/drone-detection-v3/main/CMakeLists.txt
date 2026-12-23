idf_component_register(
    SRCS "cdc_acm_vcp_example_main.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES usb esp_driver_uart esp_driver_gpio driver esp_event esp_wifi nvs_flash esp_timer esp_netif json esp_log
    )