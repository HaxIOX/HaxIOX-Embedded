#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_err.h"
#include "config_manager.h"

// 简化时间结构体
typedef struct
{
    int year, month, day;
    int hour, minute, second;
} current_time_t;

// 警报状态结构体
typedef struct
{
    // 时间同步状态
    bool time_synced;
    uint32_t last_time_sync;
    current_time_t current_time;

    // 位置状态
    bool in_destination_city;
    uint32_t city_enter_time;
    uint32_t city_exit_time;

    // 卡片连接状态
    bool card_connected;
    uint32_t card_disconnect_time;
    uint32_t last_card_check;

    // 场所预警状态
    bool in_law_enforcement_area;
    bool in_suspicious_venue;

    uint32_t last_gps_report_time;  // 上次GPS上报时间
    uint32_t last_gps_request_time; // 上次GPS请求时间

    uint32_t law_area_enter_time;
    uint32_t suspicious_enter_time;

    // 饮酒监控状态
    uint32_t last_drinking_check[3]; // 对应3个监控规则

    // 酒驾防范状态
    uint32_t last_drunk_reminder;

    // 卡片静止状态
    bool card_is_stationary;

    uint32_t stationary_start_time_ms; //进入静止状态的时间戳

    // 滞留检测状态 -
    uint8_t dwell_ap_bssid[6];      // 当前绑定的最强AP的MAC地址
    char dwell_ap_ssid[64];         //  记录SSID用于上报
    uint32_t dwell_bind_start_time; // 开始绑定当前AP的时间戳 (毫秒)
    bool is_dwelling;               // 是否已处于滞留状态（防止重复上报）
    bool gnss_is_valid;             // 当前GNSS信号是否有效
} alert_state_t;

// 全局警报状态
extern alert_state_t g_alert_state;

// 主要函数声明
esp_err_t alert_manager_init(void);
void alert_manager_start(void);
void alert_manager_task(void *pvParameters);

// 时间相关函数
esp_err_t time_service_init(void);
esp_err_t time_service_get_current_time(current_time_t *time);
esp_err_t parse_cclk_response(const char *response);
bool is_time_in_range(const char *start_time, const char *end_time, const current_time_t *current);

// 位置检查函数
bool is_in_target_city(float latitude, float longitude, const char *city);

// 静默时段检查函数
bool is_in_silent_period(const current_time_t *current);

// 出行时间检查函数
bool is_within_travel_period(const current_time_t *current);

// 警报触发函数
void trigger_time_alert(const char *type, const char *time_str);
void trigger_destination_alert(const char *type, const char *city, const char *time_str);
void trigger_card_detach_alert(void);
void trigger_venue_alert(const char *type, const char *venue_info);
void trigger_drinking_alert(int alcohol_level);
void trigger_drunk_driving_reminder(void);

// 事件处理函数
void handle_gps_update(const alert_event_t *event);
void handle_wifi_scan(const alert_event_t *event);
void handle_ble_scan(const alert_event_t *event);
void handle_timer_check(void);
void handle_drinking_detected(const alert_event_t *event);
void handle_imu_state_change(const alert_event_t *event);
// 定时检查函数
void check_travel_time(const current_time_t *now);
void check_card_detach(const current_time_t *now, uint32_t current_ms);
void check_venue_timeout(uint32_t current_ms);
void check_drinking_monitor(const current_time_t *now, uint32_t current_ms);
void check_drunk_driving_reminder(const current_time_t *now, uint32_t current_ms);
void trigger_ble_status_report(const char *status, const char *mac);

#define GPS_REPORT_INTERVAL_MS (60 * 1000) // 每分钟上报间隔

/**
 * @brief 上报GPS坐标位置
 * @param latitude 纬度
 * @param longitude 经度
 * @param is_valid GPS数据是否有效
 */
void trigger_gps_location_report(float latitude, float longitude, bool is_valid);

void trigger_stationary_alert(void);
void trigger_dwell_alert(void); //滞留上报触发
#endif // ALERT_MANAGER_H