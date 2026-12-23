#pragma once
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "protocol_examples_common.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "cJSON.h"
#include "eg800k.h"

// === 传输方式枚举 ===
typedef enum {
    MQTT_TRANSPORT_WIFI,    // 使用WiFi MQTT
    MQTT_TRANSPORT_4G       // 使用4G MQTT
} mqtt_transport_t;

// === 指令ID枚举 ===
typedef enum {
    CMD_ID_UNKNOWN,
    CMD_ID_CAM_ON,
    CMD_ID_CAM_OFF,
    CMD_ID_LED_ON,
    CMD_ID_LED_OFF,
    CMD_ID_502B_ON,
    CMD_ID_502B_OFF,
    CMD_ID_IMU_START_UPLOAD,
    CMD_ID_IMU_STOP_UPLOAD
} command_id_t;

// === 事件类型 ===
typedef enum {
    EVENT_TYPE_MQTT_COMMAND,
    EVENT_TYPE_BUTTON,
} app_event_type_t;

// === 基础结构 ===
typedef struct {
    command_id_t id; 
    int param;       
} command_message_t;

typedef enum {
    EVENT_PWR_SHORT_PRESS,
    EVENT_PWR_LONG_PRESS,
    EVENT_KEY_UP_PRESSED,
    EVENT_KEY_UP_RELEASED,
    EVENT_HEATING_VIBRATION_START,
} button_event_t;

typedef union {
    command_message_t mqtt_cmd;
    button_event_t button_event;
} app_event_payload_t;

typedef struct {
    app_event_type_t type;
    app_event_payload_t payload;
} app_event_t;

// === 全局变量 ===
extern QueueHandle_t command_queue;
extern mqtt_transport_t current_mqtt_transport;

// === 统一MQTT接口（核心功能） ===
esp_err_t unified_mqtt_publish(const char *topic, const char *data);
esp_err_t unified_mqtt_subscribe(const char *topic);
void mqtt_set_transport(mqtt_transport_t transport);

// === 初始化函数 ===
void mqtt_init_wifi(void);
void mqtt_init_4g(void);

// === 原有函数 ===
void central_control_task(void *pvParameters);
command_message_t parse_json_command(const char *data, int data_len);
void data_publish_task(void *pvParameters);
