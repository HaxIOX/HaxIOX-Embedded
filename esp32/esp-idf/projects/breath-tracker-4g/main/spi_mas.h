#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"

#include "sdkconfig.h"
#include "esp_log.h"

#define SPI_HOST SPI2_HOST
// Use default pins, same as the flash chip.
#define PIN_NUM_MISO 41
#define PIN_NUM_MOSI 2
#define PIN_NUM_CLK 1
#define PIN_NUM_CS 42

// #define EEPROM_HOST HSPI_HOST
// #define PIN_NUM_MISO 18
// #define PIN_NUM_MOSI 23
// #define PIN_NUM_CLK 19
// #define PIN_NUM_CS 13

void spi_master_init(void);
void spi_master_send_data(uint8_t* data, size_t len);
uint8_t* spi_master_receive_data(size_t len);
void spi_master_exchange_data(uint8_t* tx_data, uint8_t* rx_data, size_t len);

