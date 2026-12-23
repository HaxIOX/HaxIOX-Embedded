#ifndef UART2_RX_H
#define UART2_RX_H

#include "common.h"
void init_uart2(void);
void uart2_rx_task(void *arg);
const char *get_drone_description(uint8_t type_code);
#endif