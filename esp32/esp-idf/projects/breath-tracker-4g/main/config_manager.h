#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// 时间段结构
typedef struct
{
    char start_time[6]; // "22:00"
    char end_time[6];   // "06:00"
} time_period_t;

// 饮酒监控规则
typedef struct
{
    char time_range[16]; // ← 简化为单个字符串
    int frequency;
} drinking_rule_t;

// 目的地管理配置
typedef struct
{
    bool enabled;
    char city[32];           // "北京市"
    char arrival_time[20];   // "2025-01-31 10:00:00"
    char departure_time[20]; // "2025-01-31 17:00:00"
} destination_config_t;

// 卡片脱离预警配置

typedef struct
{
    bool enabled;
    int disconnect_timeout;
    int station_timeout;
    char silent_period[16]; // ← 简化为单个字符串
} card_detach_config_t;

// 执法机构场所预警配置
typedef struct
{
    bool enabled;
    int stay_timeout; // 停留超时(分钟)
} law_enforcement_config_t;

// 可疑场所预警配置
typedef struct
{
    bool enabled;
    int stay_timeout; // 停留超时(分钟)
} suspicious_venue_config_t;

// 酒驾防范配置
typedef struct
{
    bool enabled;
    int reminder_interval; // 提醒间隔(分钟)
} drunk_driving_config_t;

// 饮酒监控配置
typedef struct
{
    bool enabled;
    drinking_rule_t rules[3]; // 支持最多3个时间段规则
    int rule_count;           // 规则数量
} drinking_monitor_config_t;

// WiFi AP 滞留警报配置
typedef struct {
    bool enabled;
    int bond_time_min; // 滞留判定的绑定时间（分钟）
} wifi_ap_alert_config_t;

// 主配置结构体
typedef struct
{
    // 基本信息
    char terminal_id[16];       // "T001"
    char user_name[32];         // "张三"
    char user_phone[16];        // "13812345678"
    char emergency_contact[16]; // "13911111111"
    char departure_time[20];    // "2025-01-31 09:00:00"
    char return_time[20];       // "2025-01-31 18:00:00"
    char remark[64];            // "外出办事"

    // 规则配置
    destination_config_t destination_mgmt;
    card_detach_config_t card_detach;
    law_enforcement_config_t law_enforcement;
    suspicious_venue_config_t suspicious_venue;
    drunk_driving_config_t drunk_driving;
    drinking_monitor_config_t drinking_monitor;
    wifi_ap_alert_config_t wifi_ap_alert; 
} app_config_t;

// 警报事件类型
typedef enum
{
    ALERT_EVENT_GPS_UPDATE,
    ALERT_EVENT_WIFI_SCAN_RESULT,
    ALERT_EVENT_BLE_SCAN_RESULT,
    ALERT_EVENT_TIMER_CHECK,
    ALERT_EVENT_CARD_DISCONNECT,
    ALERT_EVENT_DRINKING_DETECTED,
    ALERT_EVENT_IMU_STATE_CHANGED,
} alert_event_type_t;
// IMU状态改变
typedef struct
{
    bool is_stationary;
} imu_state_change_event_t;
// GPS事件数据
typedef struct
{
    float latitude;
    float longitude;
    bool is_valid;
} gps_data_event_t;

// WiFi扫描结果
typedef struct
{
    char ssid[64];
    int rssi;
    uint8_t bssid[6];
    bool is_sensitive; // 是否为敏感SSID
} wifi_scan_result_t;

// BLE扫描结果
typedef struct
{
    char mac[18];
    int rssi;
    bool is_target; // 是否为目标设备(卡片)
} ble_scan_result_t;


// 饮酒检测数据
typedef struct
{
    int alcohol_level;
} drinking_data_t;

// 警报事件联合体
typedef union
{
    gps_data_event_t gps_data;
    wifi_scan_result_t wifi_result;
    ble_scan_result_t ble_result;
    drinking_data_t drinking_data;
    imu_state_change_event_t imu_state_change;
} alert_event_payload_t;

// 警报事件结构
typedef struct
{
    alert_event_type_t type;
    alert_event_payload_t payload;
} alert_event_t;

// 全局变量
extern app_config_t g_app_config;
extern bool g_config_loaded;
extern QueueHandle_t alert_queue;

// 函数声明
esp_err_t config_manager_init(void);
esp_err_t config_manager_parse_json(const char *json_string);
void config_manager_print_config(void);
void trigger_drinking_monitor_report(int rule_id, const char *time_range);
void trigger_task_status_report(void);
#endif // CONFIG_MANAGER_H