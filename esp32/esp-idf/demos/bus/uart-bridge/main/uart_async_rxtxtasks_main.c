/* UART asynchronous example, that uses separate RX and TX tasks

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/uart.h"
// #include "string.h"
// #include "driver/gpio.h"

// static const int RX_BUF_SIZE = 1024;

// #define TXD_PIN (GPIO_NUM_4)
// #define RXD_PIN (GPIO_NUM_5)

// void init(void)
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

// int sendData(const char* logName, const char* data)
// {
//     const int len = strlen(data);
//     const int txBytes = uart_write_bytes(UART_NUM_1, data, len);
//     ESP_LOGI(logName, "Wrote %d bytes", txBytes);
//     return txBytes;
// }

// static void tx_task(void *arg)
// {
//     static const char *TX_TASK_TAG = "TX_TASK";
//     esp_log_level_set(TX_TASK_TAG, ESP_LOG_INFO);
//     while (1) {
//         sendData(TX_TASK_TAG, "Hello world");
//         vTaskDelay(2000 / portTICK_PERIOD_MS);
//     }
// }

// static void rx_task(void *arg)
// {
//     static const char *RX_TASK_TAG = "RX_TASK";
//     esp_log_level_set(RX_TASK_TAG, ESP_LOG_INFO);
//     uint8_t* data = (uint8_t*) malloc(RX_BUF_SIZE + 1);
//     while (1) {
//         const int rxBytes = uart_read_bytes(UART_NUM_1, data, RX_BUF_SIZE, 1000 / portTICK_PERIOD_MS);
//         if (rxBytes > 0) {
//             data[rxBytes] = 0;
//             ESP_LOGI(RX_TASK_TAG, "Read %d bytes: '%s'", rxBytes, data);
//             ESP_LOG_BUFFER_HEXDUMP(RX_TASK_TAG, data, rxBytes, ESP_LOG_INFO);
//         }
//     }
//     free(data);
// }

// void app_main(void)
// {
//     init();
//     xTaskCreate(rx_task, "uart_rx_task", 1024 * 2, NULL, configMAX_PRIORITIES - 1, NULL);
//     xTaskCreate(tx_task, "uart_tx_task", 1024 * 2, NULL, configMAX_PRIORITIES - 2, NULL);
// }


// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/uart.h"
// #include "string.h"
// #include "driver/gpio.h"

// // --- 日志标签 ---
// static const char *TAG = "UART_FORWARDER";

// // --- UART 缓冲区大小 ---
// // 增大 RX 缓冲区，以更好地处理大且持续的数据包
// static const int RX_BUF_SIZE = 2048; // 可以根据实际需求进一步增大

// // --- UART 端口定义 ---
// #define UART1_NUM UART_NUM_1 // 用于接收外部数据
// #define UART2_NUM UART_NUM_2 // 用于转发数据到另一个设备/调试器

// // --- UART 引脚定义 ---
// // UART1 (接收端)
// #define UART1_TXD_PIN (GPIO_NUM_17) // 尽管UART1主要用于接收，但可以配置TX
// #define UART1_RXD_PIN (GPIO_NUM_18)

// // UART2 (发送端)
// #define UART2_TXD_PIN (GPIO_NUM_4)
// #define UART2_RXD_PIN (GPIO_NUM_5) // 如果UART2只用于发送，此RX引脚可以不连接或设置为UART_PIN_NO_CHANGE

// // --- 通用配置 ---
// #define BAUD_RATE 115200     // 波特率，请根据您的实际设备修改
// #define TASK_STACK_SIZE 4096 // 任务堆栈大小，处理大包时需要足够空间

// /**
//  * @brief 初始化指定的 UART 端口
//  *
//  * @param uart_num UART 端口号
//  * @param tx_pin TX 引脚 GPIO 编号
//  * @param rx_pin RX 引脚 GPIO 编号
//  * @param is_rx_enabled 是否启用接收功能 (即是否分配 RX 缓冲区)
//  */
// void uart_init_custom(uart_port_t uart_num, int tx_pin, int rx_pin, bool is_rx_enabled)
// {
//     const uart_config_t uart_config = {
//         .baud_rate = BAUD_RATE,
//         .data_bits = UART_DATA_8_BITS,
//         .parity = UART_PARITY_DISABLE,
//         .stop_bits = UART_STOP_BITS_1,
//         .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, // 禁用硬件流控制，除非您明确需要并正确连接了RTS/CTS
//         .source_clk = UART_SCLK_DEFAULT,
//     };

//     // 安装 UART 驱动，根据 is_rx_enabled 参数决定是否分配 RX 缓冲区
//     if (is_rx_enabled) {
//         // 对于需要接收数据的 UART，分配 RX 缓冲区
//         ESP_ERROR_CHECK(uart_driver_install(uart_num, RX_BUF_SIZE * 2, RX_BUF_SIZE * 2, 0, NULL, 0));
//     } else {
//         // 对于只发送数据的 UART，RX 缓冲区可以设置为 0
//         ESP_ERROR_CHECK(uart_driver_install(uart_num, RX_BUF_SIZE * 2, 0, 0, NULL, 0));
//     }

//     // 配置 UART 参数
//     ESP_ERROR_CHECK(uart_param_config(uart_num, &uart_config));

//     // 设置 UART 引脚
//     ESP_ERROR_CHECK(uart_set_pin(uart_num, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE)); // 禁用RTS/CTS引脚

//     // 如果 RX 引脚被使用且启用了接收功能，建议启用内部弱上拉，防止浮空
//     if (is_rx_enabled && rx_pin != UART_PIN_NO_CHANGE) {
//         gpio_set_pull_mode(rx_pin, GPIO_PULLUP_ENABLE); // 启用内部上拉
//         ESP_LOGI(TAG, "GPIO%d (UART%d RX) 已启用内部上拉。", rx_pin, uart_num);
//     }

//     ESP_LOGI(TAG, "UART%d 初始化完成, TX=%d, RX=%d, 波特率=%d", uart_num, tx_pin, rx_pin, BAUD_RATE);
// }

// /**
//  * @brief 从 UART1 读取数据并转发到 UART2 的任务
//  *
//  * @param arg 未使用
//  */
// static void uart_forward_task(void *arg)
// {
//     // 分配一个缓冲区用于从 UART1 读取数据
//     uint8_t *data = (uint8_t *)malloc(RX_BUF_SIZE + 1); // +1 用于可能的字符串终止符，虽然对二进制数据不是必须的
//     if (data == NULL) {
//         ESP_LOGE(TAG, "无法为接收缓冲区分配内存，任务即将删除。");
//         vTaskDelete(NULL);
//         return;
//     }

//     ESP_LOGI(TAG, "UART 转发任务已启动，开始监听 UART%d 数据...", UART1_NUM);

//     while (1) {
//         // 从 UART1 读取数据
//         // 使用较短的超时时间 (例如 20ms)，以便任务能更频繁地检查新数据，
//         // 这对于持续的数据流很有帮助，可以确保数据包不会在缓冲区中堆积过久。
//         // 如果数据包间有较大间隔，也可以适当增加超时时间。
//         int len = uart_read_bytes(UART1_NUM, data, RX_BUF_SIZE, pdMS_TO_TICKS(20));

//         // 如果读取到数据 (len > 0)
//         if (len > 0) {
//             // 1. 打印接收到的数据，使用 ESP_LOG_BUFFER_HEXDUMP 提供更详细的调试信息
//             ESP_LOGI(TAG, "从 UART%d 接收到 %d 字节数据:", UART1_NUM, len);
//             // ESP_LOG_BUFFER_HEXDUMP 会以十六进制和 ASCII 形式打印数据，方便查看
//             ESP_LOG_BUFFER_HEXDUMP(TAG, data, len, ESP_LOG_INFO);

//             // 2. 将数据写入 UART2 进行转发
//             int written = uart_write_bytes(UART2_NUM, (const char *)data, len);
//             if (written != len) {
//                 ESP_LOGW(TAG, "转发到 UART%d 失败。期望写入 %d 字节，实际写入 %d 字节。", UART2_NUM, len, written);
//             } else {
//                 ESP_LOGI(TAG, "已成功将 %d 字节数据转发到 UART%d", written, UART2_NUM);
//             }
//         }
//         // 不需要 else if (len < 0)，因为 uart_read_bytes 通常只在超时或成功时返回。
//         // 如果需要处理具体的错误代码，可以添加。
//     }

//     // 理论上循环不会退出，但为了代码完整性
//     free(data);
//     vTaskDelete(NULL);
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "程序启动，开始初始化 UART 端口...");
//     vTaskDelay(pdMS_TO_TICKS(1000)); // 延时 1 秒，等待系统稳定

//     // 初始化 UART1，作为接收端口，所以 is_rx_enabled 设置为 true
//     uart_init_custom(UART1_NUM, UART1_TXD_PIN, UART1_RXD_PIN, true);

//     // 初始化 UART2，作为发送端口，如果不需要接收则 is_rx_enabled 设置为 false
//     uart_init_custom(UART2_NUM, UART2_TXD_PIN, UART2_RXD_PIN, false); 
    
//     // 创建并启动数据转发任务
//     // 增加任务堆栈大小以确保稳定运行，特别是处理大包时
//     xTaskCreate(uart_forward_task, "uart_forward_task", TASK_STACK_SIZE, NULL, 10, NULL); // 优先级可以根据需要调整
    
//     ESP_LOGI(TAG, "所有初始化完成，数据转发任务已启动。");
// }





#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "string.h"
#include "driver/gpio.h"

// --- 日志标签 ---
static const char *TAG = "UART_FORWARDER";

// --- UART 缓冲区大小 ---
// 增大 RX 缓冲区，以更好地处理大且持续的数据包
static const int RX_BUF_SIZE = 2048; // 可以根据实际需求进一步增大

// --- UART 端口定义 ---
#define UART1_NUM UART_NUM_1 // 用于接收外部数据
#define UART2_NUM UART_NUM_2 // 用于转发数据到另一个设备/调试器

// --- UART 引脚定义 ---
// UART1 (接收端)
#define UART1_TXD_PIN (GPIO_NUM_32) // 尽管UART1主要用于接收，但可以配置TX
#define UART1_RXD_PIN (GPIO_NUM_33)

// UART2 (发送端)
#define UART2_TXD_PIN (GPIO_NUM_4)
#define UART2_RXD_PIN (GPIO_NUM_5) // 如果UART2只用于发送，此RX引脚可以不连接或设置为UART_PIN_NO_CHANGE

// --- 通用配置 ---
#define BAUD_RATE 115200     // 波特率，请根据您的实际设备修改
#define TASK_STACK_SIZE 4096 // 任务堆栈大小，处理大包时需要足够空间

/**
 * @brief 初始化指定的 UART 端口
 *
 * @param uart_num UART 端口号
 * @param tx_pin TX 引脚 GPIO 编号
 * @param rx_pin RX 引脚 GPIO 编号
 * @param is_rx_enabled 是否启用接收功能 (即是否分配 RX 缓冲区)
 */
void uart_init_custom(uart_port_t uart_num, int tx_pin, int rx_pin, bool is_rx_enabled)
{
    const uart_config_t uart_config = {
        .baud_rate = BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, // 禁用硬件流控制，除非您明确需要并正确连接了RTS/CTS
        .source_clk = UART_SCLK_DEFAULT,
    };

    // 安装 UART 驱动，根据 is_rx_enabled 参数决定是否分配 RX 缓冲区
    if (is_rx_enabled) {
        // 对于需要接收数据的 UART，分配 RX 缓冲区
        ESP_ERROR_CHECK(uart_driver_install(uart_num, RX_BUF_SIZE * 2, RX_BUF_SIZE * 2, 0, NULL, 0));
    } else {
        // 对于只发送数据的 UART，RX 缓冲区可以设置为 0
        ESP_ERROR_CHECK(uart_driver_install(uart_num, RX_BUF_SIZE * 2, 0, 0, NULL, 0));
    }

    // 配置 UART 参数
    ESP_ERROR_CHECK(uart_param_config(uart_num, &uart_config));

    // 设置 UART 引脚
    ESP_ERROR_CHECK(uart_set_pin(uart_num, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE)); // 禁用RTS/CTS引脚

    // 如果 RX 引脚被使用且启用了接收功能，建议启用内部弱上拉，防止浮空
    if (is_rx_enabled && rx_pin != UART_PIN_NO_CHANGE) {
        gpio_set_pull_mode(rx_pin, GPIO_PULLUP_ENABLE); // 启用内部上拉
        ESP_LOGI(TAG, "GPIO%d (UART%d RX) 已启用内部上拉。", rx_pin, uart_num);
    }

    ESP_LOGI(TAG, "UART%d 初始化完成, TX=%d, RX=%d, 波特率=%d", uart_num, tx_pin, rx_pin, BAUD_RATE);
}

/**
 * @brief 从 UART1 读取数据并转发到 UART2 的任务
 *
 * @param arg 未使用
 */
static void uart_forward_task(void *arg)
{
    // 分配一个缓冲区用于从 UART1 读取数据
    uint8_t *data = (uint8_t *)malloc(RX_BUF_SIZE + 1); // +1 用于可能的字符串终止符，虽然对二进制数据不是必须的
    if (data == NULL) {
        ESP_LOGE(TAG, "无法为接收缓冲区分配内存，任务即将删除。");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "UART 转发任务已启动，开始监听 UART%d 数据...", UART1_NUM);

    while (1) {
        // 从 UART1 读取数据
        // 使用较短的超时时间 (例如 20ms)，以便任务能更频繁地检查新数据，
        // 这对于持续的数据流很有帮助，可以确保数据包不会在缓冲区中堆积过久。
        // 如果数据包间有较大间隔，也可以适当增加超时时间。
        int len = uart_read_bytes(UART1_NUM, data, RX_BUF_SIZE, pdMS_TO_TICKS(20));

        // 如果读取到数据 (len > 0)
        if (len > 0) {
            // 1. 打印接收到的数据，使用 ESP_LOG_BUFFER_HEXDUMP 提供更详细的调试信息
            ESP_LOGI(TAG, "从 UART%d 接收到 %d 字节数据:", UART1_NUM, len);
            // ESP_LOG_BUFFER_HEXDUMP 会以十六进制和 ASCII 形式打印数据，方便查看
            ESP_LOG_BUFFER_HEXDUMP(TAG, data, len, ESP_LOG_INFO);

            // 2. 将数据写入 UART2 进行转发
            int written = uart_write_bytes(UART2_NUM, (const char *)data, len);
            if (written != len) {
                ESP_LOGW(TAG, "转发到 UART%d 失败。期望写入 %d 字节，实际写入 %d 字节。", UART2_NUM, len, written);
            } else {
                ESP_LOGI(TAG, "已成功将 %d 字节数据转发到 UART%d", written, UART2_NUM);
            }
        }
    }

    // 理论上循环不会退出，但为了代码完整性
    free(data);
    vTaskDelete(NULL);
}

void app_main(void)
{
    ESP_LOGI(TAG, "程序启动，开始初始化 UART 端口...");
    vTaskDelay(pdMS_TO_TICKS(1000)); // 延时 1 秒，等待系统稳定

    // 初始化 UART1，作为接收和发送端口
    // 注意：UART1_RXD_PIN (GPIO18) 的内部上拉已在 uart_init_custom 中处理
    uart_init_custom(UART1_NUM, UART1_TXD_PIN, UART1_RXD_PIN, true);

    // 初始化 UART2，作为发送端口
    uart_init_custom(UART2_NUM, UART2_TXD_PIN, UART2_RXD_PIN, false); 
    
    // --- 在上电后向 UART1 发送指定命令 ---
    // 发送 "AT+START\n"
    const char *cmd_start = "AT+START\n";
    int tx_bytes_start = uart_write_bytes(UART1_NUM, cmd_start, strlen(cmd_start));
    ESP_LOGI(TAG, "向 UART1 发送命令: '%s' (%d 字节)", cmd_start, tx_bytes_start);
    vTaskDelay(pdMS_TO_TICKS(100)); // 稍作延时，等待第一个命令发送完成

    // // 发送 "AT+DEBUG=X\n"
    // const char *cmd_debug = "AT+DEBUG=X\n"; // 这里的 'X' 请替换为实际的调试级别
    // int tx_bytes_debug = uart_write_bytes(UART1_NUM, cmd_debug, strlen(cmd_debug));
    // ESP_LOGI(TAG, "向 UART1 发送命令: '%s' (%d 字节)", cmd_debug, tx_bytes_debug);
    // vTaskDelay(pdMS_TO_TICKS(100)); // 稍作延时

    // 创建并启动数据转发任务
    xTaskCreate(uart_forward_task, "uart_forward_task", TASK_STACK_SIZE, NULL, 10, NULL); 
    
    ESP_LOGI(TAG, "所有初始化完成，数据转发任务已启动。");
}