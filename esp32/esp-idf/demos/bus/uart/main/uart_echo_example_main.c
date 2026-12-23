// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/uart.h"
// #include "string.h"
// #include "driver/gpio.h"

// static const int RX_BUF_SIZE = 1024;

// #define TXD_PIN (GPIO_NUM_17)
// #define RXD_PIN (GPIO_NUM_18)

// void uart_init(void)
// {
//     const uart_config_t uart_config = {
//         .baud_rate = 115200,
//         .data_bits = UART_DATA_8_BITS,
//         .parity = UART_PARITY_DISABLE,
//         .stop_bits = UART_STOP_BITS_1,
//         .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
//         .source_clk = UART_SCLK_DEFAULT,
//     };
//     // We won't use a buffer for sending data.
//     uart_driver_install(UART_NUM_1, RX_BUF_SIZE * 2, 0, 0, NULL, 0);
//     uart_param_config(UART_NUM_1, &uart_config);
//     uart_set_pin(UART_NUM_1, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
// }

// static void tx_task(void *arg)
// {
//     static const char *TX_TASK_TAG = "TX_TASK";
//     esp_log_level_set(TX_TASK_TAG, ESP_LOG_INFO);
//     while (1)
//     {
//         // sendData(TX_TASK_TAG, "Hello world");
//         // Write data to UART.
//         char *test_str = "AT\n";
//         uart_write_bytes(UART_NUM_1, (const char *)test_str, strlen(test_str));
//         vTaskDelay(2000 / portTICK_PERIOD_MS);
//         ESP_LOGI(TX_TASK_TAG, "Message sent");
//     }
// }

// static void rx_task(void *arg)
// {
//     static const char *RX_TASK_TAG = "RX_TASK";
//     esp_log_level_set(RX_TASK_TAG, ESP_LOG_INFO);
//     while (1)
//     {
//         // Read data from UART.
//         uint8_t data[128];
//         int length = 0;
//         ESP_ERROR_CHECK(uart_get_buffered_data_len(UART_NUM_1, (size_t *)&length));
//         length = uart_read_bytes(UART_NUM_1, data, length, 100);
//         if (length) {
//             data[length] = '\0';
//             ESP_LOGI(RX_TASK_TAG, "Recv str: %s", (char *) data);
//         }
//     }
// }

// void app_main(void)
// {
//     uart_init();
//     // xTaskCreate(rx_task, "uart_rx_task", 1024 * 2, NULL, configMAX_PRIORITIES - 1, NULL);
//     xTaskCreate(tx_task, "uart_tx_task", 1024 * 2, NULL, configMAX_PRIORITIES - 2, NULL);
//     xTaskCreate(rx_task, "uart_rx_task", 1024 * 2, NULL, configMAX_PRIORITIES - 1, NULL);
// }



// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/uart.h"
// #include "string.h"
// #include "driver/gpio.h"

// // --- 配置 ---
// // UART 端口号
// #define UART_PORT_NUM UART_NUM_1
// #define EG800K_PWR  GPIO_NUM_12

// // UART RX 缓冲区大小
// static const int RX_BUF_SIZE = 1024;

// // UART 引脚定义
// #define TXD_PIN (GPIO_NUM_17)
// #define RXD_PIN (GPIO_NUM_18)

// // --- 函数声明 ---
// void uart_init(void);
// static void tx_task(void *arg);
// static void rx_task(void *arg);


// void EG800k_init(void)
// {
//     gpio_config_t io_conf = {};
//     //disable interrupt
//     io_conf.intr_type = GPIO_INTR_DISABLE;
//     //set as output mode
//     io_conf.mode = GPIO_MODE_OUTPUT;
//     //bit mask of the pins that you want to set,e.g.GPIO18/19
//     io_conf.pin_bit_mask = EG800K_PWR;
//     //disable pull-down mode
//     io_conf.pull_down_en = 0;
//     //disable pull-up mode
//     io_conf.pull_up_en = 0;
//     //configure GPIO with the given settings
//     gpio_config(&io_conf);

// }
// void EG800K_power_on(void)
// {
//     // 配置 GPIO12 为输出
//     esp_rom_gpio_pad_select_gpio(EG800K_PWR);
//     gpio_set_direction(EG800K_PWR, GPIO_MODE_OUTPUT);
//     // 拉高 GPIO12 以打开 EG800K 模块电源
//     gpio_set_level(EG800K_PWR, 1);
//     vTaskDelay(100 / portTICK_PERIOD_MS); // 延时确保模块上电稳定
//     ESP_LOGI("EG800K", "Power on signal sent to EG800K module.");
// }
// /**
//  * @brief 初始化UART1
//  */
// void uart_init(void)
// {
//     const uart_config_t uart_config = {
//         .baud_rate = 115200,
//         .data_bits = UART_DATA_8_BITS,
//         .parity = UART_PARITY_DISABLE,
//         .stop_bits = UART_STOP_BITS_1,
//         .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
//         .source_clk = UART_SCLK_DEFAULT,
//     };

//     // 安装UART驱动，设置RX缓冲区，不设置TX缓冲区，不使用事件队列和中断
//     ESP_ERROR_CHECK(uart_driver_install(UART_PORT_NUM, RX_BUF_SIZE * 2, 0, 0, NULL, 0));
//     // 配置UART参数
//     ESP_ERROR_CHECK(uart_param_config(UART_PORT_NUM, &uart_config));
//     // 设置UART引脚
//     ESP_ERROR_CHECK(uart_set_pin(UART_PORT_NUM, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
// }

// /**
//  * @brief 发送数据的任务
//  * 周期性地发送 "AT\r\n"
//  */
// static void tx_task(void *arg)
// {
//     static const char *TX_TASK_TAG = "TX_TASK";
//     esp_log_level_set(TX_TASK_TAG, ESP_LOG_INFO);
//     ESP_LOGI(TX_TASK_TAG, "Task started.");

//     while (1)
//     {
//         // AT命令通常需要以回车符(\r)和换行符(\n)结尾
//         const char *at_command = "AT\r\n";
//         const int len = strlen(at_command);

//         // 将数据写入UART端口
//         const int txBytes = uart_write_bytes(UART_PORT_NUM, at_command, len);

//         // 打印发送日志
//         ESP_LOGI(TX_TASK_TAG, "Wrote %d bytes: '%s'", txBytes, at_command);

//         // 每隔2秒发送一次
//         vTaskDelay(2000 / portTICK_PERIOD_MS);
//     }
// }

// /**
//  * @brief 接收数据的任务
//  * 持续监听UART端口，接收到数据后打印
//  */
// static void rx_task(void *arg)
// {
//     static const char *RX_TASK_TAG = "RX_TASK";
//     esp_log_level_set(RX_TASK_TAG, ESP_LOG_INFO);
//     ESP_LOGI(RX_TASK_TAG, "Task started.");

//     // 分配一块内存用于接收数据
//     uint8_t* data = (uint8_t*) malloc(RX_BUF_SIZE + 1);

//     while (1)
//     {
//         // 从UART读取数据
//         // uart_read_bytes 是一个阻塞函数，当缓冲区没有数据时，它会等待指定的时间(20ms)。
//         // 这避免了在此任务中进行空转轮询，从而极大地提高了效率。
//         const int rxBytes = uart_read_bytes(UART_PORT_NUM, data, RX_BUF_SIZE, 20 / portTICK_PERIOD_MS);

//         // 如果读取到了数据
//         if (rxBytes > 0) {
//             // 在数据末尾添加字符串结束符
//             data[rxBytes] = 0;
//             // 以字符串形式打印接收到的数据
//             ESP_LOGI(RX_TASK_TAG, "Read %d bytes: '%s'", rxBytes, data);
//             // 以十六进制形式打印接收到的数据，便于调试不可见字符
//             ESP_LOG_BUFFER_HEXDUMP(RX_TASK_TAG, data, rxBytes, ESP_LOG_INFO);
//         }
//     }
//     // 释放内存（虽然在while(1)中，这行代码永远不会执行，但是一个好的编程习惯）
//     free(data);
// }

// void app_main(void)
// {
//     // 初始化UART
//     EG800k_init();
//     EG800K_power_on();
//     vTaskDelay(1000 / portTICK_PERIOD_MS); // 等待模块上
//     uart_init();
//     ESP_LOGI("MAIN", "UART initialized.");

//     // 创建发送任务和接收任务
//     xTaskCreate(rx_task, "uart_rx_task", 1024 * 2, NULL, 10, NULL);
//     xTaskCreate(tx_task, "uart_tx_task", 1024 * 2, NULL, 5, NULL);
//     ESP_LOGI("MAIN", "Tasks created.");
// }

/////////////////////////////////////////////////////////////////////////////////////////////

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "string.h"
#include "pwr.h"
// 配置定义
#define UART_PORT_NUM   UART_NUM_1
#define EG800K_PWR      GPIO_NUM_12
#define TXD_PIN         GPIO_NUM_17
#define RXD_PIN         GPIO_NUM_18
#define RX_BUF_SIZE     1024

static const char *TAG = "EG800K";

/**
 * @brief EG800K模块开机控制 - 拉高1秒实现开机
 */
void EG800K_power_on(void)
{
    // 配置GPIO12为输出模式
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << EG800K_PWR),  // 修复：使用正确的位掩码
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    gpio_config(&io_conf);
    
    ESP_LOGI(TAG, "Starting EG800K power on sequence...");
    
    // 拉高GPIO12
    gpio_set_level(EG800K_PWR, 1);
    ESP_LOGI(TAG, "GPIO12 HIGH - Power signal ON");
    
    // 保持1秒
    vTaskDelay(5000 / portTICK_PERIOD_MS);
    
    // // 拉低GPIO12完成开机序列
    // gpio_set_level(EG800K_PWR, 0);
    // ESP_LOGI(TAG, "GPIO12 LOW - Power sequence completed");
    
    // // 等待模块启动
    // vTaskDelay(2000 / portTICK_PERIOD_MS);
}

/**
 * @brief 初始化UART
 */
void uart_init(void)
{
    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT_NUM, RX_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_PORT_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT_NUM, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    ESP_LOGI(TAG, "UART initialized - TXD:%d, RXD:%d", TXD_PIN, RXD_PIN);

    int txBytes = uart_write_bytes(UART_PORT_NUM, "AT\r\n", strlen("AT\r\n"));
    ESP_LOGI("TX", "Sent %d bytes: %s", txBytes, "AT");
    vTaskDelay(500 / portTICK_PERIOD_MS);
    uart_write_bytes(UART_PORT_NUM, "AT+QGPS=1\r\n", strlen("AT+QGPS=1\r\n"));
    vTaskDelay(500 / portTICK_PERIOD_MS);
    uart_write_bytes(UART_PORT_NUM, "AT+CIMI\r\n", strlen("AT+CIMI\r\n"));
    // uart_write_bytes(UART_PORT_NUM, "AT+QGPSCFG=\"outport\"\r\n", strlen("AT+QGPSCFG=\"outport\"\r\n"));
    // 发送指令来关闭NMEA自动输出
 vTaskDelay(500 / portTICK_PERIOD_MS);
uart_write_bytes(UART_PORT_NUM, "AT+QGPSCFG=\"outport\",\"none\"\r\n", strlen("AT+QGPSCFG=\"outport\",\"none\"\r\n"));

vTaskDelay(500 / portTICK_PERIOD_MS);
uart_write_bytes(UART_PORT_NUM, "AT+QGPSCFG=\"nmeasrc\",1\r\n", strlen("AT+QGPSCFG=\"nmeasrc\",1\r\n"));
vTaskDelay(65000 / portTICK_PERIOD_MS);

uart_write_bytes(UART_PORT_NUM, "AT+QGPSGNMEA=\"GSV\"\r\n", strlen("AT+QGPSGNMEA=\"GSV\"\r\n"));

    vTaskDelay(60000 / portTICK_PERIOD_MS);  // 每3秒发送一次
}

/**
 * @brief UART发送任务
 */
static void tx_task(void *arg)
{
    while (1) {
        const char *at_cmd = "AT+QGPSLOC=0\r\n";
        int txBytes = uart_write_bytes(UART_PORT_NUM, at_cmd, strlen(at_cmd));
        ESP_LOGI("TX", "Sent %d bytes: %s", txBytes, "AT");
        vTaskDelay(30000 / portTICK_PERIOD_MS);  // 每3秒发送一次
    }
}

/**
 * @brief UART接收任务
 */
static void rx_task(void *arg)
{
    uint8_t *data = malloc(RX_BUF_SIZE + 1);
    
    while (1) {
        int rxBytes = uart_read_bytes(UART_PORT_NUM, data, RX_BUF_SIZE, 100 / portTICK_PERIOD_MS);
        
        if (rxBytes > 0) {
            data[rxBytes] = '\0';  // 添加字符串结束符
            ESP_LOGI("RX", "Received %d bytes: %s", rxBytes, (char*)data);
            
            // 十六进制显示（调试用）
            ESP_LOG_BUFFER_HEXDUMP("RX_HEX", data, rxBytes, ESP_LOG_INFO);
        }
    }
    
    free(data);
}

/**
 * @brief 主程序
 */
void app_main(void)
{
    pwr_init(); // 初始化电源管理
    vTaskDelay(1000 / portTICK_PERIOD_MS); // 等待电源稳定
    ESP_LOGI(TAG, "=== EG800K Module Control Started ===");
    
    // 1. 执行开机序列
    EG800K_power_on();
    
    // 2. 初始化UART
    uart_init();
    
    // 3. 创建通信任务
    xTaskCreate(rx_task, "uart_rx", 2048*3, NULL, 10, NULL);
    xTaskCreate(tx_task, "uart_tx", 2048, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "All tasks created successfully");
}






#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "string.h"
#include "pwr.h" // 如果您有pwr.h请取消注释

// 配置定义
#define UART_PORT_NUM   UART_NUM_1
#define EG800K_PWR      GPIO_NUM_12
#define TXD_PIN         GPIO_NUM_17
#define RXD_PIN         GPIO_NUM_18
#define RX_BUF_SIZE     1024

static const char *TAG = "EG800K_TEST";

/**
 * @brief 发送AT指令的辅助函数
 */
static void send_at_command(const char* command, int delay_ms)
{
    char log_cmd[128];
    strncpy(log_cmd, command, sizeof(log_cmd) - 1);
    log_cmd[sizeof(log_cmd) - 1] = '\0';
    for (char *p = log_cmd; *p; ++p) {
        if (*p == '\r' || *p == '\n') *p = ' ';
    }
    ESP_LOGI(TAG, "--> Sending Command: %s", log_cmd);
    uart_write_bytes(UART_PORT_NUM, command, strlen(command));
    if (delay_ms > 0) vTaskDelay(delay_ms / portTICK_PERIOD_MS);
}

/**
 * @brief EG800K模块开机控制
 */
void EG800K_power_on(void)
{
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << EG800K_PWR),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    gpio_config(&io_conf);
    
    ESP_LOGI(TAG, "Starting EG800K power on sequence...");
    gpio_set_level(EG800K_PWR, 1);
    ESP_LOGI(TAG, "GPIO12 HIGH - Power signal ON");
    vTaskDelay(5000 / portTICK_PERIOD_MS);
}

/**
 * @brief 初始化UART
 */
void uart_init(void)
{
    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT_NUM, RX_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_PORT_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT_NUM, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    ESP_LOGI(TAG, "UART initialized - TXD:%d, RXD:%d", TXD_PIN, RXD_PIN);
}

/**
 * @brief UART接收任务
 */
static void rx_task(void *arg)
{
    uint8_t *data = malloc(RX_BUF_SIZE + 1);
    while (1) {
        int rxBytes = uart_read_bytes(UART_PORT_NUM, data, RX_BUF_SIZE, 200 / portTICK_PERIOD_MS);
        if (rxBytes > 0) {
            data[rxBytes] = '\0';
            ESP_LOGI("RX", "<-- Received %d bytes:\n%s", rxBytes, (char*)data);
        }
    }
    free(data);
}

/**
 * @brief AT指令发送和测试任务 (已更新)
 */
static void at_command_task(void *arg)
{
    vTaskDelay(5000 / portTICK_PERIOD_MS);
    ESP_LOGI(TAG, "--- Starting Module Initialization Commands ---");

    // --- 一次性的初始化和配置指令 ---
    send_at_command("AT\r\n", 1000);
    send_at_command("AT+CPIN?\r\n", 2000); // 检查SIM卡状态
    send_at_command("AT+QGPS=1\r\n", 1000); // 开启GNSS
    // send_at_command("AT+QGPSCFG=\"nmeasrc\",1\r\n", 1000);
    send_at_command("AT+QGPSGNMEA=\"GGA\"\r\n", 1000);
    // send_at_command("AT+QGPSCFG=\"outport\",\"uartdebug\"\r\n", 1000);
    ESP_LOGI(TAG, "--- Module Initialization Complete. Starting Periodic Queries. ---");
    
    // --- 周期性地发送查询指令 ---
    while (1) {
        ESP_LOGI(TAG, "--- New Query Cycle ---");
        
        // --- 网络状态查询 ---
        send_at_command("AT+CSQ\r\n", 3000);       // 查询网络信号强度
        send_at_command("AT+CREG?\r\n", 3000);      // 查询网络注册状态 (GSM)
        send_at_command("AT+CGREG?\r\n", 3000);     // 查询网络注册状态 (GPRS/LTE)
        send_at_command("AT+COPS?\r\n", 3000);      // 查询当前运营商
        
        // --- GNSS状态查询 ---
        send_at_command("AT+QGPSGNMEA=\"GSV\"\r\n", 3000); // 查询可见卫星
        // send_at_command("AT+QGPSLOC=0\r\n", 3000);         // 查询定位信息

        ESP_LOGI(TAG, "--- Query Cycle End, Waiting for 20 seconds... ---");
        vTaskDelay(20000 / portTICK_PERIOD_MS);
    }
}

/**
 * @brief 主程序
 */
void app_main(void)
{
    pwr_init(); // 如果您有电源管理模块请取消注释
    vTaskDelay(1000 / portTICK_PERIOD_MS); // 等待电源
    ESP_LOGI(TAG, "=== EG800K Module Control Started ===");
    
    EG800K_power_on();
    uart_init();
    
    xTaskCreate(rx_task, "uart_rx_task", 2048*2, NULL, 10, NULL);
    xTaskCreate(at_command_task, "at_command_task", 2048*2, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "All tasks created successfully");
}



