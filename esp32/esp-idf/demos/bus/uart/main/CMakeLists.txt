idf_component_register(SRCS "pwr.c" "uart_echo_example_main.c"
                    INCLUDE_DIRS "."
                    REQUIRES nvs_flash bt driver)
