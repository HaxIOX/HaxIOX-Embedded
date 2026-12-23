#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <inttypes.h> // 添加这个头文件以支持PRIu32等宏

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi_types.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "cJSON.h"
#include "uart_handler.h"
#include "wifi_sniffer.h"
#include "buzzer.h"
#include "uart2_rx.h"
#include "dji_model.h"

// --- Common TAG ---
extern const char *TAG;

// --- UART Configuration ---
// UART2 for receiving from detection board
#define UART2_NUM UART_NUM_2
#define UART2_TX_PIN (GPIO_NUM_15) // Change this to your actual pin
#define UART2_RX_PIN (GPIO_NUM_16) // Change this to your actual pin

// UART1 for forwarding processed data
#define FORWARD_UART_NUM UART_NUM_1
#define FORWARD_UART_TX_PIN (GPIO_NUM_17) // Change this to your actual pin43,44
#define FORWARD_UART_RX_PIN (GPIO_NUM_18) // Change this to your actual pin, or UART_PIN_NO_CHANGE if not used for RX

#define UART_BAUD_RATE 115200
#define UART1_BAUD_RATE 9600
#define UART_BUF_SIZE (1024)
#define LINE_BUF_SIZE (128)

// // --- UART Data Processing and Forwarding ---
extern QueueHandle_t uart2_queue;
extern char uart2_line_buffer[LINE_BUF_SIZE];
extern int uart2_line_buffer_idx;

// --- Buzzer Configuration ---
#define BUZZER_GPIO GPIO_NUM_4 // 蜂鸣器连接的GPIO引脚
// 蜂鸣器开启和关闭的持续时间 (为了实现“滴”声效果)
#define BUZZER_ON_DURATION_MS pdMS_TO_TICKS(200)  // 蜂鸣器鸣叫时长 (200毫秒)
#define BUZZER_OFF_DURATION_MS pdMS_TO_TICKS(800) // 蜂鸣器间隔时长 (800毫秒)

// WiFi嗅探配置
#define MAX_PKT_SIZE 512
#define DJI_OUI_0 0xFA
#define DJI_OUI_1 0x0B
#define DJI_OUI_2 0xBC
#define DJI_VENDOR_TYPE 0x0D

// --- WiFi Sniffer Configuration ---
extern QueueHandle_t pkt_queue;

#define MAX_PKT_SIZE 512
// #define MIN_PRINT_INTERVAL      pdMS_TO_TICKS(100) // Not directly used with JSON output

// 队列配置
#define FORWARD_QUEUE_SIZE 10
#define MAX_JSON_LEN 2048

// ===== 全局变量声明 =====
extern volatile bool drone_detected_flag;
extern TickType_t last_drone_detection_tick;
extern QueueHandle_t forward_uart_queue;

// --- Drone Detection Board Data Parsing ---
typedef struct
{
    uint8_t type_code;
    const char *description;
} drone_type_map_t;
// ===== wifisniff =====
typedef struct
{
    uint16_t len;
    wifi_pkt_rx_ctrl_t rx_ctrl;
    uint8_t payload[MAX_PKT_SIZE];
} pkt_item_t;

// ===== 函数声明 =====
const char *get_drone_description(uint8_t type_code);
void init_global_variables(void);

#endif // COMMON_H