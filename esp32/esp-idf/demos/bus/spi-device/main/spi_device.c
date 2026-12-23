// #include "spi_device.h"

// static const char* TAG = "SPI_SLAVE";

// // 数据缓冲区
// WORD_ALIGNED_ATTR uint8_t slave_rx_buffer[128];
// WORD_ALIGNED_ATTR uint8_t slave_tx_buffer[128];

// void spi_slave_init(void)
// {
//     esp_err_t ret;
    
//     // SPI总线配置
//     spi_bus_config_t buscfg = {
//         .miso_io_num = PIN_NUM_MISO,
//         .mosi_io_num = PIN_NUM_MOSI,
//         .sclk_io_num = PIN_NUM_CLK,
//         .quadwp_io_num = -1,
//         .quadhd_io_num = -1,
//     };
    
//     // SPI从机配置
//     spi_slave_interface_config_t slvcfg = {
//         .mode = 0,                  // SPI模式0
//         .spics_io_num = PIN_NUM_CS, // CS引脚
//         .queue_size = 3,            // 事务队列大小
//         .flags = 0,
//     };
    
//     // 初始化SPI总线
//     ret = spi_slave_initialize(SPI2_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
//     ESP_ERROR_CHECK(ret);
//     ESP_LOGI(TAG, "SPI slave initialized");
    
//     // 准备发送给主机的数据
//     strcpy((char*)slave_tx_buffer, "Hello Master!");
// }

// void spi_slave_task(void *pvParameter)
// {
//     esp_err_t ret;
//     spi_slave_transaction_t t;
    
//     while (1) {
//         // 清空缓冲区
//         memset(&slave_rx_buffer, 0, sizeof(slave_rx_buffer));
//         memset(&t, 0, sizeof(t));
        
//         // 设置事务参数
//         t.length = sizeof(slave_rx_buffer) * 8;  // 最大接收长度（位）
//         t.tx_buffer = slave_tx_buffer;           // 发送缓冲区
//         t.rx_buffer = slave_rx_buffer;           // 接收缓冲区
        
//         // 等待主机发起事务
//         ESP_LOGI(TAG, "Waiting for master...");
//         ret = spi_slave_transmit(SPI2_HOST, &t, portMAX_DELAY);
//         ESP_ERROR_CHECK(ret);
        
//         // 打印接收到的数据
//         if (t.trans_len > 0) {
//             ESP_LOGI(TAG, "Received %d bits from master: %.*s", 
//                      t.trans_len, t.trans_len/8, slave_rx_buffer);
//         }
        
//         // 更新发送数据
//         static int counter = 0;
//         snprintf((char*)slave_tx_buffer, sizeof(slave_tx_buffer), 
//                  "Response %d", counter++);
//     }
// }

// spi_device.h

#include "spi_device.h"
static const char* TAG = "SPI_SLAVE";

// 全局设备状态
static device_state_t g_device_state = {
    .led_on = false,
    .cam_on = false,
    .led_brightness = 0,
    .last_cmd_time = 0
};

// 数据缓冲区 - 按结构体大小对齐
WORD_ALIGNED_ATTR uint8_t slave_rx_buffer[128];
WORD_ALIGNED_ATTR uint8_t slave_tx_buffer[128];

void gpio_control_init(void)
{
    // 配置LED引脚
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << LED_GPIO_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_config);
    gpio_set_level(LED_GPIO_PIN, 0);

    // 配置CAM引脚
    gpio_config_t cam_config = {
        .pin_bit_mask = (1ULL << CAM_POWER_PIN) | (1ULL << CAM_ENABLE_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&cam_config);
    gpio_set_level(CAM_POWER_PIN, 0);
    gpio_set_level(CAM_ENABLE_PIN, 0);

    ESP_LOGI(TAG, "GPIO控制初始化完成");
}

bool execute_command(const spi_cmd_t *cmd, spi_response_t *response)
{
    if (cmd == NULL || response == NULL) {
        return false;
    }

    // 初始化响应
    memset(response, 0, sizeof(spi_response_t));
    response->status = 1; // 默认成功
    
    // 更新最后命令时间
    g_device_state.last_cmd_time = xTaskGetTickCount();

    ESP_LOGI(TAG, "执行命令: ID=%d, 参数=%d", cmd->id, cmd->param);

    switch (cmd->id) {
        case CMD_ID_LED_ON:
            gpio_set_level(LED_GPIO_PIN, 1);
            g_device_state.led_on = true;
            g_device_state.led_brightness = (cmd->param > 0) ? cmd->param : 100;
            strcpy(response->message, "LED_ON_OK");
            ESP_LOGI(TAG, "LED开启，亮度: %lu", g_device_state.led_brightness);
            break;

        case CMD_ID_LED_OFF:
            gpio_set_level(LED_GPIO_PIN, 0);
            g_device_state.led_on = false;
            g_device_state.led_brightness = 0;
            strcpy(response->message, "LED_OFF_OK");
            ESP_LOGI(TAG, "LED关闭");
            break;

        case CMD_ID_CAM_ON:
            // 先开启电源，再使能
            gpio_set_level(CAM_POWER_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(100)); // 等待电源稳定
            gpio_set_level(CAM_ENABLE_PIN, 1);
            g_device_state.cam_on = true;
            strcpy(response->message, "CAM_ON_OK");
            ESP_LOGI(TAG, "摄像头开启");
            break;

        case CMD_ID_CAM_OFF:
            // 先关闭使能，再关闭电源
            gpio_set_level(CAM_ENABLE_PIN, 0);
            vTaskDelay(pdMS_TO_TICKS(50));
            gpio_set_level(CAM_POWER_PIN, 0);
            g_device_state.cam_on = false;
            strcpy(response->message, "CAM_OFF_OK");
            ESP_LOGI(TAG, "摄像头关闭");
            break;

        case CMD_ID_UNKNOWN:
        default:
            response->status = 0;
            response->error_code = 0x1001; // 未知命令错误
            strcpy(response->message, "UNKNOWN_CMD");
            ESP_LOGW(TAG, "未知命令: %d", cmd->id);
            return false;
    }

    // 设置设备状态位
    response->device_state = (g_device_state.led_on ? 0x01 : 0x00) |
                            (g_device_state.cam_on ? 0x02 : 0x00);

    return true;
}

// 验证接收到的命令数据
bool validate_command(const spi_cmd_t *cmd)
{
    if (cmd == NULL) {
        return false;
    }

    // 检查命令ID范围
    if (cmd->id < CMD_ID_UNKNOWN || cmd->id > CMD_ID_LED_OFF) {
        ESP_LOGW(TAG, "无效的命令ID: %d", cmd->id);
        return false;
    }

    // 检查参数范围（根据具体需求调整）
    if (cmd->param < 0 || cmd->param > 1000) {
        ESP_LOGW(TAG, "参数超出范围: %d", cmd->param);
        return false;
    }

    return true;
}

void spi_slave_init(void)
{
    esp_err_t ret;
    
    // 初始化GPIO控制
    gpio_control_init();
    
    // SPI总线配置
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 128,
    };
    
    // SPI从机配置
    spi_slave_interface_config_t slvcfg = {
        .mode = 0,                  // SPI模式0
        .spics_io_num = PIN_NUM_CS, // CS引脚
        .queue_size = 3,            // 事务队列大小
        .flags = 0,
        .post_setup_cb = NULL,
        .post_trans_cb = NULL,
    };
    
    // 初始化SPI总线
    ret = spi_slave_initialize(SPI2_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, "SPI从机初始化完成");
    
    // 初始化发送缓冲区
    spi_response_t *init_response = (spi_response_t*)slave_tx_buffer;
    init_response->status = 1;
    init_response->device_state = 0;
    init_response->error_code = 0;
    strcpy(init_response->message, "SLAVE_READY");
}

void spi_slave_task(void *pvParameter)
{
    esp_err_t ret;
    spi_slave_transaction_t t;
    uint32_t transaction_count = 0;
    
    ESP_LOGI(TAG, "SPI从机任务启动，等待主机命令...");
    
    while (1) {
        // 清空接收缓冲区
        memset(slave_rx_buffer, 0, sizeof(slave_rx_buffer));
        memset(&t, 0, sizeof(t));
        
        // 设置事务参数
        t.length = sizeof(slave_rx_buffer) * 8;  // 最大接收长度（位）
        t.tx_buffer = slave_tx_buffer;           // 发送缓冲区
        t.rx_buffer = slave_rx_buffer;           // 接收缓冲区
        
        // 等待主机发起事务
        ESP_LOGI(TAG, "等待主机事务 #%lu...", ++transaction_count);
        ret = spi_slave_transmit(SPI2_HOST, &t, portMAX_DELAY);
        
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "SPI传输错误: %s", esp_err_to_name(ret));
            continue;
        }
        
        ESP_LOGI(TAG, "收到 %d 位数据", t.trans_len);
        
        // 检查是否收到足够的数据
        if (t.trans_len >= sizeof(spi_cmd_t) * 8) {
            // 解析命令
            spi_cmd_t *received_cmd = (spi_cmd_t*)slave_rx_buffer;
            
            ESP_LOGI(TAG, "解析命令: ID=%d, 参数=%d", 
                     received_cmd->id, received_cmd->param);
            
            // 验证命令
            if (validate_command(received_cmd)) {
                // 执行命令并准备响应
                spi_response_t *response = (spi_response_t*)slave_tx_buffer;
                
                if (execute_command(received_cmd, response)) {
                    ESP_LOGI(TAG, "命令执行成功: %s", response->message);
                } else {
                    ESP_LOGW(TAG, "命令执行失败: %s", response->message);
                }
                
                ESP_LOGI(TAG, "设备状态: LED=%s, CAM=%s", 
                         g_device_state.led_on ? "ON" : "OFF",
                         g_device_state.cam_on ? "ON" : "OFF");
                         
            } else {
                // 准备错误响应
                spi_response_t *error_response = (spi_response_t*)slave_tx_buffer;
                error_response->status = 0;
                error_response->error_code = 0x1002; // 验证失败
                strcpy(error_response->message, "INVALID_CMD");
            }
            
        } else {
            ESP_LOGW(TAG, "接收数据不足，期望 %d 位，实际 %d 位", 
                     sizeof(spi_cmd_t) * 8, t.trans_len);
            
            // 准备错误响应
            spi_response_t *error_response = (spi_response_t*)slave_tx_buffer;
            error_response->status = 0;
            error_response->error_code = 0x1003; // 数据长度错误
            strcpy(error_response->message, "DATA_SHORT");
        }
        
        // 可选：添加处理间隔
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// 获取设备状态的辅助函数
device_state_t* get_device_state(void)
{
    return &g_device_state;
}

// 用于调试的状态打印函数
void print_device_status(void)
{
    ESP_LOGI(TAG, "=== 设备状态 ===");
    ESP_LOGI(TAG, "LED: %s (亮度: %lu%%)", 
             g_device_state.led_on ? "开启" : "关闭", 
             g_device_state.led_brightness);
    ESP_LOGI(TAG, "摄像头: %s", g_device_state.cam_on ? "开启" : "关闭");
    ESP_LOGI(TAG, "最后命令时间: %lu", g_device_state.last_cmd_time);
    ESP_LOGI(TAG, "===============");
}