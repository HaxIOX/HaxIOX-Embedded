#include <stdio.h>
#include "spi.h"
static const char TAG[] = "main";
void app_main(void)
{
    // 初始化SPI主机
    spi_master_init();
    
    uint8_t tx_data[] = "Hello Slave!";
    uint8_t rx_data[32];
    
    while (1) {
        // 发送数据到从机
        ESP_LOGI(TAG, "Sending data to slave...");
        spi_master_send_data(tx_data, strlen((char*)tx_data));
        
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        
        // 同时发送和接收数据
        memset(rx_data, 0, sizeof(rx_data));
        ESP_LOGI(TAG, "Exchanging data with slave...");
        spi_master_exchange_data(tx_data, rx_data, strlen((char*)tx_data));
        
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}