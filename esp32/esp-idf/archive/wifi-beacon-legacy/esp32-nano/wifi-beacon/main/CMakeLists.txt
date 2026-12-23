idf_component_register(
    SRCS "hello_world_main.c"        # 改成你的源文件名
    INCLUDE_DIRS ""
    REQUIRES esp_wifi esp_netif esp_event nvs_flash
)
