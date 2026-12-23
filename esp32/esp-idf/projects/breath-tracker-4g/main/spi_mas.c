#include <stdio.h>
#include "spi_mas.h"
static const char TAG[] = "SPI_MASTER";

spi_transaction_t spi_trans;


spi_device_handle_t spi_handle;

void spi_master_init(void)
{
    esp_err_t ret;
    
    // SPI总线配置
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4092,
    };
    
    // SPI设备配置
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1000000,  // 1MHz时钟频率
        .mode = 0,                  // SPI模式0 (CPOL=0, CPHA=0)
        .spics_io_num = PIN_NUM_CS, // CS引脚
        .queue_size = 7,            // 事务队列大小
    };
    
    // 初始化SPI总线
    ret = spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, "SPI bus initialized");
    
    // 添加SPI设备
    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi_handle);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, "SPI device added");
}

void spi_master_send_data(uint8_t* data, size_t len)
{
    esp_err_t ret;
    spi_transaction_t t;
    
    memset(&t, 0, sizeof(t));
    t.length = len * 8;  // 长度以位为单位
    t.tx_buffer = data;  // 发送数据缓冲区
    
    ret = spi_device_transmit(spi_handle, &t);
    ESP_ERROR_CHECK(ret);
    
    ESP_LOGI(TAG, "Data sent: %.*s", len, data);
}

uint8_t* spi_master_receive_data(size_t len)
{
    esp_err_t ret;
    spi_transaction_t t;
    static uint8_t rx_buffer[256];
    
    memset(&t, 0, sizeof(t));
    memset(rx_buffer, 0, sizeof(rx_buffer));
    
    t.length = len * 8;      // 长度以位为单位
    t.rx_buffer = rx_buffer; // 接收数据缓冲区
    
    ret = spi_device_transmit(spi_handle, &t);
    ESP_ERROR_CHECK(ret);
    
    ESP_LOGI(TAG, "Data received: %.*s", len, rx_buffer);
    return rx_buffer;
}

void spi_master_exchange_data(uint8_t* tx_data, uint8_t* rx_data, size_t len)
{
    esp_err_t ret;
    spi_transaction_t t;
    
    memset(&t, 0, sizeof(t));
    t.length = len * 8;      // 长度以位为单位
    t.tx_buffer = tx_data;   // 发送数据缓冲区
    t.rx_buffer = rx_data;   // 接收数据缓冲区
    
    ret = spi_device_transmit(spi_handle, &t);
    ESP_ERROR_CHECK(ret);
    
    ESP_LOGI(TAG, "TX: %.*s, RX: %.*s", len, tx_data, len, rx_data);
}

