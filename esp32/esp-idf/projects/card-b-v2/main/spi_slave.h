#ifndef SPI_SLAVE_H
#define SPI_SLAVE_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

void spi_slave_init(void);
void spi_slave_task_start(QueueHandle_t event_queue);

#endif // SPI_SLAVE_H
