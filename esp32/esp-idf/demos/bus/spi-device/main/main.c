#include <stdio.h>
#include "spi_device.h"
#define TAG "MAIN"
void app_main(void)
{
    // 初始化SPI从机
    spi_slave_init();
    
    // 创建SPI从机处理任务
    xTaskCreate(spi_slave_task, "spi_slave_task", 4096, NULL, 5, NULL);
    
    // 主循环
    while (1) {
        ESP_LOGI(TAG, "SPI Slave running...");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}