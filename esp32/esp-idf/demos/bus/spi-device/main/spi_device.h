
#pragma once
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "driver/spi_slave.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"


#define PIN_NUM_MISO 41
#define PIN_NUM_MOSI 2
#define PIN_NUM_CLK  1
#define PIN_NUM_CS   42

// LED和CAM控制引脚
#define LED_GPIO_PIN    48
#define CAM_POWER_PIN   4
#define CAM_ENABLE_PIN  5


// 命令定义 - 与主机保持一致
typedef enum {
    CMD_ID_UNKNOWN = 0,
    CMD_ID_CAM_ON,
    CMD_ID_CAM_OFF,
    CMD_ID_LED_ON,
    CMD_ID_LED_OFF
} command_id_t;

// 命令结构体 - 与主机保持一致
typedef struct {
    command_id_t id;
    int param;
} spi_cmd_t;

// 响应结构体
typedef struct {
    uint8_t status;      // 0=失败, 1=成功
    uint8_t device_state; // 设备当前状态
    uint16_t error_code;  // 错误代码
    char message[12];     // 状态消息
} spi_response_t;

// 设备状态
typedef struct {
    bool led_on;
    bool cam_on;
    uint32_t led_brightness;
    uint32_t last_cmd_time;
} device_state_t;

// 函数声明
void spi_slave_init(void);
void spi_slave_task(void *pvParameter);
void gpio_control_init(void);
bool execute_command(const spi_cmd_t *cmd, spi_response_t *response);

