// eg800k.h - EG800K最简封装头文件
#ifndef EG800K_H
#define EG800K_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include "mqtt.h"
#include "config_manager.h"  // 新增
#include "alert_manager.h"
typedef enum {
    STATE_START,                // 开始
    STATE_SEND_AT,              // 发送 "AT"
    STATE_WAIT_AT_OK,           // 等待 "AT" 的 "OK"
    STATE_SEND_CPIN,            // 发送 "AT+CPIN?"
    STATE_WAIT_CPIN_OK,         // 等待 "CPIN" 的 "OK"
    STATE_SEND_CREG,            // 发送 "AT+CREG?"
    STATE_WAIT_CREG_OK,         // 等待 "CREG" 的 "+CREG: 0,1" 或 "+CREG: 0,5"
    STATE_SEND_GPS_ON,          // 开启GPS
    STATE_WAIT_GPS_ON_OK,       // 等待GPS开启的 "OK"
    STATE_SEND_MQTT_VER,        // 设置MQTT版本
    STATE_WAIT_MQTT_VER_OK,     // 等待版本设置的 "OK"
    STATE_SEND_MQTT_OPEN,       // 连接MQTT服务器
    STATE_WAIT_MQTT_OPEN_OK,    // 等待连接成功的 "+QMTOPEN: 0,0"
    STATE_SEND_MQTT_CONN,       // MQTT认证
    STATE_WAIT_MQTT_CONN_OK,    // 等待认证成功的 "+QMTCONN: 0,0,0"
     STATE_SEND_SUB,             // 发送订阅指令
    STATE_WAIT_SUB_OK,          // 等待订阅成功的 "+QMTSUB: ..."
    STATE_DONE,                 // 初始化完成
    STATE_ERROR,                // 初始化失败
    STATE_IDLE                  // 空闲状态 (初始化后进入)
} eg800k_init_state_t;

// 2. 定义状态变量和同步信号量
// static volatile eg800k_init_state_t s_init_state = STATE_IDLE;
// static SemaphoreHandle_t s_init_done_semaphore = NULL;
extern esp_err_t parse_cclk_response(const char *response);


#define EG800K_UART_NUM UART_NUM_1
#define EG800K_TXD_PIN GPIO_NUM_17
#define EG800K_RXD_PIN GPIO_NUM_18
#define EG800K_PWR_PIN GPIO_NUM_12
#define EG800K_RX_BUF_SIZE 1024*4

typedef struct
{
    float latitude;
    float longitude;
    float altitude;
    int satellites;
    bool is_valid;
    char timestamp[20];
} gnss_data_t;
typedef struct {
    char data[EG800K_RX_BUF_SIZE];
    int len;
} uart_rx_message_t;

// 队列句柄声明
extern QueueHandle_t eg800k_parse_queue;
// 外部队列引用
extern QueueHandle_t command_queue;

void eg800k_init(void);
void eg800k_power_on(void);
esp_err_t eg800k_mqtt_publish(const char *topic, const char *data);
esp_err_t eg800k_mqtt_subscribe(const char *topic);
esp_err_t eg800k_get_gnss_data(gnss_data_t *gnss_data);
void eg800k_uart_rx_task(void *pvParameters);
esp_err_t eg800k_get_current_time(void);
void eg800k_parse_task(void *pvParameters);
// 在 eg800k.h 中添加
#endif