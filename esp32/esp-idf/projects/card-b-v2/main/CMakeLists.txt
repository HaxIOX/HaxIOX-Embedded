set(srcs
    "main.c"
    "camera.c"
    "ui.c"
    "display.c"
    "sd_card.c"
    "spi_slave.c"
    "event_handler.c"
)

idf_component_register(SRCS ${srcs}
                       INCLUDE_DIRS "."
                       REQUIRES fatfs sd_card json esp_timer esp_lcd driver esp_psram
                       )

