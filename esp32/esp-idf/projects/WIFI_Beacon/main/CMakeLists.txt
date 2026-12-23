set(MAIN_SRCS
    "hello_world_main.c"
    "remote_id_protocol.c"
    "gb46750_encoder.c"
    "gb46750_wifi_tx.c"
    "open_drone_id_adapter.c"
    "open_drone_id_simulator.c"
)
set(MAIN_REQUIRES esp_wifi esp_netif esp_event esp_timer nvs_flash opendroneid)

file(READ "${CMAKE_CURRENT_LIST_DIR}/gb46750_config.h" GB46750_CONFIG_TEXT)
if(GB46750_CONFIG_TEXT MATCHES "#define[ \t]+GB46750_TX_TRANSPORT[ \t]+GB46750_TRANSPORT_BLE")
    list(APPEND MAIN_SRCS
        "open_drone_id_ble_tx.c"
    )
    list(APPEND MAIN_REQUIRES bt opendroneid)
endif()

idf_component_register(
    SRCS ${MAIN_SRCS}
    INCLUDE_DIRS ""
    REQUIRES ${MAIN_REQUIRES}
)
