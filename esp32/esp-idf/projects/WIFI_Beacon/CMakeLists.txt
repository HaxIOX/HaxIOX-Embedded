# WIFI_Beacon/CMakeLists.txt
cmake_minimum_required(VERSION 3.16)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/main/gb46750_config.h")

set(PROJECT_SDKCONFIG "${CMAKE_SOURCE_DIR}/sdkconfig")
file(READ "${CMAKE_SOURCE_DIR}/main/gb46750_config.h" GB46750_CONFIG_TEXT)

if(GB46750_CONFIG_TEXT MATCHES "#define[ \t]+GB46750_TX_TRANSPORT[ \t]+GB46750_TRANSPORT_BLE")
    set(PROJECT_SDKCONFIG "${CMAKE_SOURCE_DIR}/sdkconfig.ble")
endif()

# ESP-IDF VS Code 1.10 misreads a one-line cache assignment as a file path.
set(
    SDKCONFIG
    "${PROJECT_SDKCONFIG}"
    CACHE FILEPATH "Project sdkconfig file"
    FORCE
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(WIFI_Beacon)
