#include "alert_manager.h"
#include "wifi_scanner.h"
#include "ble_scanner.h"
#include "mqtt.h"
#include "gm_502b.h"
#include "eg800k.h"
#include "esp_log.h"
#include "esp_system.h"
#include <string.h>
#include <time.h>
#include <stdio.h>
#include "gm_502b.h"
static const char *TAG = "ALERT_MANAGER";
static int s_blow_count = 0;
#define DRINKING_THRESHOLD 10
static int last_calibration_day = 0;
// 全局警报状态
alert_state_t g_alert_state = {0};

// 定时器和任务句柄
static TimerHandle_t periodic_timer = NULL;
static TaskHandle_t alert_task_handle = NULL;

// 添加GPS上报状态跟踪
static uint32_t last_gps_report_time = 0;
#define GPS_REPORT_INTERVAL_MS (60 * 1000) // 每分钟上报一次

// 敏感场所关键词
// static const char *law_enforcement_keywords[] = {
//     "Police", "police", "公安", "派出所", "交警", "执法", "POLICE",
//     "法院", "检察院", "监狱", "PSB", NULL};

// static const char *suspicious_venue_keywords[] = {
//     "KTV", "ktv", "酒吧", "夜总会", "按摩", "足浴", "娱乐城", "洗浴", "休闲",
//     "桑拿", "洗浴中心", "按摩院", "SPA", "会所", "网吧", "Bar", NULL};
// 定时器回调
static void periodic_timer_callback(TimerHandle_t xTimer)
{
    alert_event_t timer_event = {
        .type = ALERT_EVENT_TIMER_CHECK};

    if (alert_queue != NULL)
    {
        xQueueSend(alert_queue, &timer_event, 0);
    }
}

esp_err_t alert_manager_init(void)
{
    ESP_LOGI(TAG, "初始化警报管理器");

    time_service_init();
    memset(&g_alert_state, 0, sizeof(g_alert_state));

    periodic_timer = xTimerCreate("alert_timer",
                                  pdMS_TO_TICKS(30000),
                                  pdTRUE,
                                  NULL,
                                  periodic_timer_callback);

    if (periodic_timer == NULL)
    {
        ESP_LOGE(TAG, "创建定时器失败");
        return ESP_FAIL;
    }

    return ESP_OK;
}

void alert_manager_start(void)
{
    //     if (!g_config_loaded)
    //     {
    //         ESP_LOGW(TAG, "配置未加载，无法启动警报管理器");
    //         return;
    //     }
    //  if (!g_config_loaded) {
    //         ESP_LOGW(TAG, "配置未加载，使用默认配置启动Alert Manager");
    //         strcpy(g_app_config.terminal_id, "T001");
    //         strcpy(g_app_config.user_name, "DefaultUser");
    //         strcpy(g_app_config.user_phone, "13800000000");
    //         g_app_config.card_detach.enabled = true;
    //         g_app_config.card_detach.disconnect_timeout = 30;
    //         g_config_loaded = true;
    //     }
    if (xTimerIsTimerActive(periodic_timer))
    {
        ESP_LOGW(TAG, "定时器已在运行，暂时旧定时器");
        xTimerStop(periodic_timer, 0);
    }
    if (alert_task_handle != NULL)
    {
        ESP_LOGW(TAG, "警报管理器已在运行，跳过重复启动");
        // return;
    }
    else if (xTaskCreate(alert_manager_task, "alert_mgr", 12288, NULL, 6, &alert_task_handle) != pdTRUE)
    {
        ESP_LOGE(TAG, "创建警报管理器任务失败");
        return;
    }

    if (xTimerStart(periodic_timer, 0) != pdPASS)
    {
        ESP_LOGE(TAG, "启动定时器失败");
    }

    ESP_LOGW(TAG, "警报管理器已启动或已使用新配置更新");
    // 发送一个命令来启动 IMU 任务，让它在后台持续运行
    app_event_t imu_start_event = {
        .type = EVENT_TYPE_MQTT_COMMAND,
        .payload.mqtt_cmd = {.id = CMD_ID_IMU_START_UPLOAD, .param = 0}};
    if (command_queue != NULL)
    {
        xQueueSend(command_queue, &imu_start_event, 0);
        ESP_LOGI(TAG, "已发送启动IMU后台监控的命令");
    }
}

void alert_manager_task(void *pvParameters)
{
    alert_event_t received_event;
    ESP_LOGI(TAG, "警报管理器任务开始运行");

    while (1)
    {
        // ESP_LOGI(TAG, "收到事件类型: %d", received_event.type);
        if (xQueueReceive(alert_queue, &received_event, pdMS_TO_TICKS(5000)) == pdTRUE)
        {

            switch (received_event.type)
            {
            case ALERT_EVENT_GPS_UPDATE:
                handle_gps_update(&received_event);
                break;

            case ALERT_EVENT_WIFI_SCAN_RESULT:
                handle_wifi_scan(&received_event);
                break;

            case ALERT_EVENT_BLE_SCAN_RESULT:
                ESP_LOGI(TAG, "处理BLE扫描事件");
                handle_ble_scan(&received_event);
                break;

            case ALERT_EVENT_TIMER_CHECK:
                handle_timer_check();
                break;

            case ALERT_EVENT_DRINKING_DETECTED:
                handle_drinking_detected(&received_event);
                break;
            case ALERT_EVENT_IMU_STATE_CHANGED:
                handle_imu_state_change(&received_event);
                break;
            default:
                ESP_LOGW(TAG, "未知事件类型: %d", received_event.type);
                break;
            }
        }
    }
}

// GPS更新处理
void handle_gps_update(const alert_event_t *event)
{
    // 无效则返回
    //  if (!event->payload.gps_data.is_valid)
    //  {
    //      return;
    //  }

    float lat = event->payload.gps_data.latitude;
    float lon = event->payload.gps_data.longitude;
    bool is_valid = event->payload.gps_data.is_valid;
    g_alert_state.gnss_is_valid = is_valid;
    uint32_t current_ms = esp_log_timestamp();

    ESP_LOGI(TAG, "GPS更新: 緯度=%.6f, 經度=%.6f, 有效=%s", lat, lon, is_valid ? "是" : "否");

    // 新增：定时GPS坐标上报（每分钟一次）
    if ((current_ms - last_gps_report_time) >= GPS_REPORT_INTERVAL_MS)
    {
        trigger_gps_location_report(lat, lon, is_valid);
        last_gps_report_time = current_ms;
    }

    // 原有的目的地管理逻辑保持不变
    if (g_app_config.destination_mgmt.enabled)
    {
        bool in_city = is_in_target_city(lat, lon, g_app_config.destination_mgmt.city);

        if (in_city && !g_alert_state.in_destination_city)
        {
            // 进入目的地城市
            g_alert_state.in_destination_city = true;
            g_alert_state.city_enter_time = esp_log_timestamp();

            current_time_t now;
            char time_str[20] = "未知时间";
            if (time_service_get_current_time(&now) == ESP_OK)
            {
                snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d:%02d",
                         now.year, now.month, now.day, now.hour, now.minute, now.second);
            }

            ESP_LOGI(TAG, "进入目的地城市: %s，时间: %s", g_app_config.destination_mgmt.city, time_str);
            trigger_destination_alert("arrival", g_app_config.destination_mgmt.city, time_str);

            // 启动扫描
            start_wifi_scan();
        }
        else if (!in_city && g_alert_state.in_destination_city)
        {
            // 离开目的地城市
            g_alert_state.in_destination_city = false;
            g_alert_state.city_exit_time = esp_log_timestamp();

            current_time_t now;
            char time_str[20] = "未知时间";
            if (time_service_get_current_time(&now) == ESP_OK)
            {
                snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d:%02d",
                         now.year, now.month, now.day, now.hour, now.minute, now.second);
            }

            ESP_LOGI(TAG, "离开目的地城市: %s，时间: %s", g_app_config.destination_mgmt.city, time_str);
            trigger_destination_alert("departure", g_app_config.destination_mgmt.city, time_str);
        }
    }
}

// WiFi扫描处理
void handle_wifi_scan(const alert_event_t *event)
{
    const wifi_scan_result_t *result = &event->payload.wifi_result;
    char bssid_str[18];
    sprintf(bssid_str, "%02x:%02x:%02x:%02x:%02x:%02x", result->bssid[0], result->bssid[1],
            result->bssid[2], result->bssid[3], result->bssid[4], result->bssid[5]);

    ESP_LOGI(TAG, "收到最强AP信息: SSID=%s, BSSID=%s, RSSI=%d", result->ssid, bssid_str, result->rssi);

    // 比较当前最强的 AP 是否与上次记录的相同
    if (memcmp(g_alert_state.dwell_ap_bssid, result->bssid, 6) != 0)
    {
        ESP_LOGI(TAG, "绑定的最强AP已变更，重置滞留计时器。");
        // 更新绑定的AP信息
        memcpy(g_alert_state.dwell_ap_bssid, result->bssid, 6);
        strncpy(g_alert_state.dwell_ap_ssid, result->ssid, sizeof(g_alert_state.dwell_ap_ssid) - 1);
        g_alert_state.dwell_ap_ssid[sizeof(g_alert_state.dwell_ap_ssid) - 1] = '\0';
        // 重置计时器和状态
        g_alert_state.dwell_bind_start_time = esp_log_timestamp();
        g_alert_state.is_dwelling = false;
    }
    else
    {
        // 如果AP相同，则不做任何事，等待 handle_timer_check 来判断时间
        ESP_LOGI(TAG, "依然连接在同一AP，滞留计时器继续...");
    }
}
// BLE扫描处理 - 触发卡片脱离警报
void handle_ble_scan(const alert_event_t *event)
{
    const char *mac = event->payload.ble_result.mac;
    int rssi = event->payload.ble_result.rssi;
    bool is_target = event->payload.ble_result.is_target;

    ESP_LOGI(TAG, "处理BLE事件: MAC=%s, RSSI=%d, 目标=%s",
             mac, rssi, is_target ? "是" : "否");

    if (is_target)
    {
        bool was_connected = g_alert_state.card_connected;

        // 关键修复：基于rssi值判断连接状态
        g_alert_state.card_connected = (rssi > 0); // rssi=1表示连接，rssi=0表示断开
        g_alert_state.last_card_check = esp_log_timestamp();

        ESP_LOGI(TAG, "卡片状态更新: 之前=%s, 当前=%s",
                 was_connected ? "已连接" : "未连接",
                 g_alert_state.card_connected ? "已连接" : "未连接");

        // 新增：立即上报连接/断开状态
        if (was_connected && !g_alert_state.card_connected)
        {
            // 卡片断开连接
            g_alert_state.card_disconnect_time = esp_log_timestamp();
            ESP_LOGW(TAG, "⚠️ 检测到卡片断开连接，开始计时");

            // 立即上报断开状态
            trigger_ble_status_report("disconnected", mac);
        }
        else if (!was_connected && g_alert_state.card_connected)
        {
            // 卡片重新连接
            g_alert_state.card_disconnect_time = 0;
            ESP_LOGI(TAG, "✓ 卡片重新连接");

            // 立即上报连接状态
            trigger_ble_status_report("connected", mac);
        }

        // 保留原有的卡片脱离检查逻辑
        if (g_app_config.card_detach.enabled)
        {
            // 原有逻辑保持不变...
        }
    }
}

// 定时检查处理
void handle_timer_check(void)
{
    current_time_t now;
    if (time_service_get_current_time(&now) != ESP_OK)
    {
        ESP_LOGI(TAG, "时间未同步，请求同步");
        eg800k_get_current_time();
        return;
    }

    uint32_t current_ms = esp_log_timestamp();
    static uint32_t last_report_time = 0;
    static uint32_t last_gps_request_time = 0;

    // 每60秒
    if ((current_ms - last_gps_request_time) > 60000)
    {
        ESP_LOGI(TAG, "请求GPS数据更新");
        gnss_data_t temp_gnss;
        esp_err_t ret = eg800k_get_gnss_data(&temp_gnss);
        if (ret == ESP_OK)
        {
            ESP_LOGI(TAG, "GPS数据获取成功，纬度: %.6f, 经度: %.6f",
                     temp_gnss.latitude, temp_gnss.longitude);
        }
        last_gps_request_time = current_ms;
    }
    // 1分钟扫描一次
    static uint32_t last_wifi_scan_time = 0;
    if (g_config_loaded &&                                                                 // 确保配置已加载
        (g_app_config.law_enforcement.enabled || g_app_config.suspicious_venue.enabled) && // 确保功能已启用
        (current_ms - last_wifi_scan_time) > (1 * 60 * 1000))                              // 1分钟间隔
    {
        ESP_LOGI(TAG, "执行周期性WiFi扫描...");
        start_wifi_scan();
        last_wifi_scan_time = current_ms;
    }
    // 滞留判断
    // 当前不能处于已上报过的“滞留”状态 (防止重复上报)
    if (g_app_config.wifi_ap_alert.enabled &&
        g_alert_state.dwell_bind_start_time > 0 &&
        !g_alert_state.is_dwelling)
    {
        // 条件3: 当前没有有效的GNSS信号
        if (!g_alert_state.gnss_is_valid)
        {
            uint32_t current_ms = esp_log_timestamp();
            uint32_t bind_duration_minutes = (current_ms - g_alert_state.dwell_bind_start_time) / (60 * 1000);

            ESP_LOGI(TAG, "滞留检测: 已绑定AP %lu 分钟 (配置阈值: %d 分钟)，GNSS无效。",
                     bind_duration_minutes, g_app_config.wifi_ap_alert.bond_time_min);

            // ▼▼▼ 将硬编码的 30 替换为配置变量 ▼▼▼
            if (bind_duration_minutes >= g_app_config.wifi_ap_alert.bond_time_min)
            {
                ESP_LOGW(TAG, "滞留条件满足！触发滞留警报！");
                trigger_dwell_alert();
                g_alert_state.is_dwelling = true;
            }
        }
        else
        {
            ESP_LOGI(TAG, "滞留检测: GNSS信号有效，重置滞留计时器。");
            g_alert_state.dwell_bind_start_time = 0;
        }
    }

    // 设备当前必须处于静止状态 (计时器已启动)
    if (g_alert_state.card_is_stationary && g_alert_state.stationary_start_time_ms > 0)
    {
        uint32_t stationary_duration_min = (current_ms - g_alert_state.stationary_start_time_ms) / (60 * 1000);
        // 使用您重命名后的变量，这里假设是30分钟
        if (stationary_duration_min >= g_app_config.card_detach.station_timeout)
        {
            // 条件2: 判断当前是否在静默时段
            if (is_in_silent_period(&now))
            {
                ESP_LOGI(TAG, "设备已静止超过30分钟，但处于静默时段，不报警。");
            }
            else
            {
                // 不在静默时段内，触发警报
                ESP_LOGW(TAG, "设备已在非静默时段静止超过30分钟，触发警报！");
                trigger_stationary_alert();
            }

            // 关键：无论是否报警，都重置计时器，以避免在下一个检查周期重复触发
            // 这意味着下一次静止报警需要重新再静止30分钟
            g_alert_state.stationary_start_time_ms = 0;
        }
    }
    // 1. 检查出行时间
    check_travel_time(&now);

    // 2. 检查卡片脱离
    if (g_app_config.card_detach.enabled)
    {
        check_card_detach(&now, current_ms);
    }

    // 3. 检查场所停留超时
    check_venue_timeout(current_ms);

    // 4. 检查饮酒监控
    if (g_app_config.drinking_monitor.enabled)
    {
        check_drinking_monitor(&now, current_ms);
    }

    // 5. 检查酒驾防范提醒
    if (g_app_config.drunk_driving.enabled)
    {
        check_drunk_driving_reminder(&now, current_ms);
    }
    // 6. 定期标定R0
    // 条件1: 时间已过早上7点   条件2: 今天尚未校准过
    if (now.hour >= 7)
    {
        // 条件2: R0当前是无效的 (无论是从未标定，还是从NVS加载了无效值)
        if (!gm502b_is_calibrated())
        {

            // 为了避免过于频繁地重试，增加一个重试间隔，例如每10分钟
            static uint32_t last_recalibration_attempt = 0;
            uint32_t time_since_last_attempt = (current_ms - last_recalibration_attempt) / 1000 / 60;

            if (last_recalibration_attempt == 0 || time_since_last_attempt >= 10)
            {
                ESP_LOGW(TAG, "R0当前无效，尝试执行每日校准...");
                send_gm502b_command(SENSOR_CMD_RECALIBRATE_R0, 0);
                last_recalibration_attempt = current_ms; // 更新尝试时间
                return;
            }
        }
    }

    // 7. 定期上报状态（每30分钟）
    if ((current_ms - last_report_time) > (30 * 60 * 1000))
    {
        trigger_task_status_report();
        last_report_time = current_ms;
    }
}

// 饮酒检测处理 - 触发饮酒警报
void handle_drinking_detected(const alert_event_t *event)
{
    int alcohol_level = event->payload.drinking_data.alcohol_level;
    ESP_LOGW(TAG, " 检测到饮酒: 酒精浓度 %d", alcohol_level);
    if (alcohol_level > DRINKING_THRESHOLD)
    {
        ESP_LOGW(TAG, " 酒精浓度超标，触发警报！");
        trigger_drinking_alert(alcohol_level); // 只有超标时才发送MQTT警报
    }
    else
    {
        ESP_LOGI(TAG, "酒精浓度未超标，无需警报。");
    }
}

// 出行时间检查
void check_travel_time(const current_time_t *now)
{
    ESP_LOGD(TAG, "当前时间: %04d-%02d-%02d %02d:%02d:%02d",
             now->year, now->month, now->day, now->hour, now->minute, now->second);
}

// 卡片脱离检查
void check_card_detach(const current_time_t *now, uint32_t current_ms)
{
    // 条件1：卡片未连接且有断开时间记录
    if (!g_alert_state.card_connected && g_alert_state.card_disconnect_time > 0)
    {
        // 条件3：计算断开持续时间
        uint32_t disconnect_duration = (current_ms - g_alert_state.card_disconnect_time) / 1000;

        // 条件4：超过配置的超时时间
        if (disconnect_duration >= g_app_config.card_detach.disconnect_timeout)
        {
            ESP_LOGW(TAG, "卡片断开超时，触发警报");
            trigger_card_detach_alert();

            // 重置断开时间，避免重复警报
            g_alert_state.card_disconnect_time = 0;
        }
    }
}

// 场所停留超时检查
// alert_manager.c

void check_venue_timeout(uint32_t current_ms)
{
    // 检查执法场所停留超时
    if (g_alert_state.in_law_enforcement_area && g_alert_state.law_area_enter_time > 0)
    {
        uint32_t stay_duration = (current_ms - g_alert_state.law_area_enter_time) / 1000 / 60;
        if (stay_duration >= g_app_config.law_enforcement.stay_timeout)
        {
            ESP_LOGW(TAG, "⚠️ 执法场所停留超时");
            trigger_venue_alert("lawEnforcementTimeout", "停留超时");
            // [FIX] 重置为0，直到离开并重新进入该区域后才重新开始计时
            g_alert_state.law_area_enter_time = 0;
        }
    }

    // 检查可疑场所停留超时
    if (g_alert_state.in_suspicious_venue && g_alert_state.suspicious_enter_time > 0)
    {
        uint32_t stay_duration = (current_ms - g_alert_state.suspicious_enter_time) / 1000 / 60;
        if (stay_duration >= g_app_config.suspicious_venue.stay_timeout)
        {
            ESP_LOGW(TAG, " 可疑场所停留超时");
            trigger_venue_alert("suspiciousVenueTimeout", "停留超时");
            // [FIX] 重置为0，直到离开并重新进入该区域后才重新开始计时
            g_alert_state.suspicious_enter_time = 0;
        }
    }
}
// 饮酒监控检查
void check_drinking_monitor(const current_time_t *now, uint32_t current_ms)
{
    for (int i = 0; i < g_app_config.drinking_monitor.rule_count; i++)
    {
        drinking_rule_t *rule = &g_app_config.drinking_monitor.rules[i];

        // 从 "18:00-23:00" 格式解析
        char start_time[6] = {0};
        char end_time[6] = {0};

        char *separator = strchr(rule->time_range, '-');
        if (separator == NULL)
        {
            ESP_LOGW(TAG, "规则%d时间格式错误", i + 1);
            continue;
        }

        int start_len = separator - rule->time_range;
        if (start_len >= sizeof(start_time))
        {
            continue;
        }

        strncpy(start_time, rule->time_range, start_len);
        start_time[start_len] = '\0';
        strncpy(end_time, separator + 1, sizeof(end_time) - 1);

        if (is_time_in_range(start_time, end_time, now))
        {
            uint32_t time_since_last = (current_ms - g_alert_state.last_drinking_check[i]) / 1000 / 60;

            if (time_since_last >= rule->frequency)
            {
                ESP_LOGI(TAG, "执行定时饮酒检测 (规则%d: %s)", i + 1, rule->time_range);
                app_event_t sensor_on_event = {
                    .type = EVENT_TYPE_MQTT_COMMAND,
                    .payload.mqtt_cmd = {.id = CMD_ID_502B_ON, .param = 0}};
                if (xQueueSend(command_queue, &sensor_on_event, 0) == pdTRUE)
                {
                    ESP_LOGI(TAG, "已发送打开酒精传感器命令");
                }
                else
                {
                    ESP_LOGW(TAG, "发送打开酒精传感器命令失败");
                }

                g_alert_state.last_drinking_check[i] = current_ms;
                // trigger_drinking_monitor_report(i+1, rule->time_range);
            }
        }
    }
}

// 酒驾防范提醒检查
void check_drunk_driving_reminder(const current_time_t *now, uint32_t current_ms)
{
    uint32_t time_since_last = (current_ms - g_alert_state.last_drunk_reminder) / 1000 / 60;

    if (time_since_last >= g_app_config.drunk_driving.reminder_interval)
    {
        ESP_LOGI(TAG, "发送酒驾防范提醒");
        trigger_drunk_driving_reminder();
        g_alert_state.last_drunk_reminder = current_ms;
    }
}
// IMU状态变更检测
void handle_imu_state_change(const alert_event_t *event)
{
    bool is_stationary = event->payload.imu_state_change.is_stationary;
    g_alert_state.card_is_stationary = is_stationary;
    ESP_LOGI(TAG, "同步卡片状态为: %s", is_stationary ? "静止" : "运动");

    if (is_stationary)
    {
        // 如果状态变更为“静止”，则记录当前时间戳
        g_alert_state.stationary_start_time_ms = esp_log_timestamp();
    }
    else
    {
        // 如果状态变更为“运动”，则清零时间戳
        g_alert_state.stationary_start_time_ms = 0;
    }
}
// 时间服务实现
esp_err_t time_service_init(void)
{
    ESP_LOGI(TAG, "初始化时间服务");
    memset(&g_alert_state.current_time, 0, sizeof(g_alert_state.current_time));
    g_alert_state.time_synced = false;
    g_alert_state.last_time_sync = 0;
    return ESP_OK;
}

esp_err_t time_service_get_current_time(current_time_t *time)
{
    if (time == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t current_time_ms = esp_log_timestamp();

    if (!g_alert_state.time_synced || (current_time_ms - g_alert_state.last_time_sync) > (60 * 60 * 1000))
    {
        ESP_LOGI(TAG, "请求时间同步");
        eg800k_get_current_time();

        if (!g_alert_state.time_synced)
        {
            vTaskDelay(pdMS_TO_TICKS(3000));
        }
    }

    if (g_alert_state.time_synced)
    {
        uint32_t elapsed_seconds = (current_time_ms - g_alert_state.last_time_sync) / 1000;

        current_time_t calc_time = g_alert_state.current_time;
        calc_time.second += elapsed_seconds % 60;
        calc_time.minute += (elapsed_seconds / 60) % 60;
        calc_time.hour += (elapsed_seconds / 3600) % 24;

        if (calc_time.second >= 60)
        {
            calc_time.second -= 60;
            calc_time.minute++;
        }
        if (calc_time.minute >= 60)
        {
            calc_time.minute -= 60;
            calc_time.hour++;
        }
        if (calc_time.hour >= 24)
        {
            calc_time.hour -= 24;
            calc_time.day++;
        }

        *time = calc_time;
        return ESP_OK;
    }
    else
    {
        ESP_LOGW(TAG, "时间尚未同步");
        return ESP_FAIL;
    }
}

esp_err_t parse_cclk_response(const char *response)
{
    if (response == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "解析时间响应: %s", response);

    const char *cclk_line = strstr(response, "+CCLK:");
    if (cclk_line == NULL)
    {
        return ESP_FAIL;
    }

    const char *time_start = strchr(cclk_line, '"');
    if (time_start == NULL)
    {
        return ESP_FAIL;
    }
    time_start++;

    const char *time_end = strchr(time_start, '"');
    if (time_end == NULL)
    {
        return ESP_FAIL;
    }

    char time_str[32];
    int len = time_end - time_start;
    if (len >= sizeof(time_str))
    {
        return ESP_FAIL;
    }

    strncpy(time_str, time_start, len);
    time_str[len] = '\0';

    ESP_LOGI(TAG, "提取时间字符串: %s", time_str);

    int year, month, day, hour, minute, second, tz_value;
    char tz_sign;

    int parsed = sscanf(time_str, "%d/%d/%d,%d:%d:%d%c%d",
                        &year, &month, &day, &hour, &minute, &second,
                        &tz_sign, &tz_value);

    if (parsed < 7)
    {
        ESP_LOGE(TAG, "时间格式解析失败");
        return ESP_FAIL;
    }

    // 转换为北京时间(UTC+8)
    hour += 8;
    if (hour >= 24)
    {
        hour -= 24;
        day++;
        if (day > 31)
        {
            day = 1;
            month++;
            if (month > 12)
            {
                month = 1;
                year++;
            }
        }
    }

    g_alert_state.current_time.year = 2000 + year;
    g_alert_state.current_time.month = month;
    g_alert_state.current_time.day = day;
    g_alert_state.current_time.hour = hour;
    g_alert_state.current_time.minute = minute;
    g_alert_state.current_time.second = second;

    g_alert_state.time_synced = true;
    g_alert_state.last_time_sync = esp_log_timestamp();

    ESP_LOGI(TAG, "✓ 时间同步成功: %04d-%02d-%02d %02d:%02d:%02d",
             g_alert_state.current_time.year, g_alert_state.current_time.month,
             g_alert_state.current_time.day, g_alert_state.current_time.hour,
             g_alert_state.current_time.minute, g_alert_state.current_time.second);

    return ESP_OK;
}

bool is_time_in_range(const char *start_time, const char *end_time, const current_time_t *current)
{
    if (start_time == NULL || end_time == NULL || current == NULL)
    {
        return false;
    }

    int start_h, start_m, end_h, end_m;
    if (sscanf(start_time, "%d:%d", &start_h, &start_m) != 2 ||
        sscanf(end_time, "%d:%d", &end_h, &end_m) != 2)
    {
        return false;
    }

    int current_minutes = current->hour * 60 + current->minute;
    int start_minutes = start_h * 60 + start_m;
    int end_minutes = end_h * 60 + end_m;

    if (start_minutes <= end_minutes)
    {
        return (current_minutes >= start_minutes && current_minutes <= end_minutes);
    }
    else
    {
        return (current_minutes >= start_minutes || current_minutes <= end_minutes);
    }
}

// 静默时段检查 - 从单个字符串解析
bool is_in_silent_period(const current_time_t *current)
{
    if (!g_app_config.card_detach.enabled || current == NULL)
    {
        return false;
    }

    char *period = g_app_config.card_detach.silent_period;
    if (strlen(period) == 0)
    {
        return false;
    }

    char start_time[6] = {0};
    char end_time[6] = {0};

    char *separator = strchr(period, '-');
    if (separator == NULL)
    {
        return false;
    }

    int start_len = separator - period;
    if (start_len >= sizeof(start_time))
    {
        return false;
    }

    strncpy(start_time, period, start_len);
    start_time[start_len] = '\0';
    strncpy(end_time, separator + 1, sizeof(end_time) - 1);

    return is_time_in_range(start_time, end_time, current);
}

bool is_in_target_city(float latitude, float longitude, const char *city)
{
    if (strcmp(city, "北京市") == 0)
    {
        return (latitude >= 39.4 && latitude <= 41.0 &&
                longitude >= 115.7 && longitude <= 117.4);
    }
    else if (strcmp(city, "上海市") == 0)
    {
        return (latitude >= 30.7 && latitude <= 31.9 &&
                longitude >= 120.9 && longitude <= 121.9);
    }
    else if (strcmp(city, "深圳市") == 0)
    {
        return (latitude >= 22.4 && latitude <= 22.8 &&
                longitude >= 113.8 && longitude <= 114.7);
    }
    else if (strcmp(city, "大连市") == 0)
    {
        return (latitude >= 38.8 && latitude <= 39.2 &&
                longitude >= 121.5 && longitude <= 122.0);
    }

    ESP_LOGW(TAG, "未知目标城市: %s", city);
    return false;
}
// ========== 卡片脱离触发函数 ==========
void trigger_ble_status_report(const char *status, const char *mac)
{
    cJSON *report = cJSON_CreateObject();
    cJSON_AddStringToObject(report, "reportType", "bleStatus");
    cJSON_AddStringToObject(report, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(report, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(report, "userPhone", g_app_config.user_phone);
    cJSON_AddStringToObject(report, "cardMac", mac);
    cJSON_AddStringToObject(report, "status", status);
    // cJSON_AddNumberToObject(report, "timestamp", esp_log_timestamp());

    // 添加当前时间字符串
    current_time_t now;
    if (time_service_get_current_time(&now) == ESP_OK)
    {
        char time_str[20];
        snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d:%02d",
                 now.year, now.month, now.day, now.hour, now.minute, now.second);
        cJSON_AddStringToObject(report, "actualTime", time_str);
    }

    char *json_string = cJSON_PrintUnformatted(report);
    if (json_string)
    {
        ESP_LOGI(TAG, "上报BLE状态: %s, MAC: %s", status, mac);
        unified_mqtt_publish("/reports/bleStatus", json_string);
        free(json_string);
    }
    cJSON_Delete(report);
}
// ========== 警报触发函数 ==========
void trigger_destination_alert(const char *type, const char *city, const char *time_str)
{
    cJSON *alert = cJSON_CreateObject();
    cJSON_AddStringToObject(alert, "alertType", "destination");
    cJSON_AddStringToObject(alert, "subType", type);
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "userPhone", g_app_config.user_phone);
    cJSON_AddStringToObject(alert, "city", city);
    cJSON_AddStringToObject(alert, "actualTime", time_str);
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/destination", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}

void trigger_card_detach_alert(void)
{
    cJSON *alert = cJSON_CreateObject();
    cJSON_AddStringToObject(alert, "alertType", "cardDetach");
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "userPhone", g_app_config.user_phone);
    cJSON_AddStringToObject(alert, "emergencyContact", g_app_config.emergency_contact);
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/cardDetach", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}
void trigger_venue_alert(const char *type, const char *venue_info)
{
    cJSON *alert = cJSON_CreateObject();
    cJSON_AddStringToObject(alert, "alertType", "venue");
    cJSON_AddStringToObject(alert, "subType", type);
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "userPhone", g_app_config.user_phone);
    cJSON_AddStringToObject(alert, "venueInfo", venue_info);
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/venue", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}

void trigger_drinking_alert(int alcohol_level)
{
    cJSON *alert = cJSON_CreateObject();
    cJSON_AddStringToObject(alert, "alertType", "drinking");
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "userPhone", g_app_config.user_phone);
    cJSON_AddNumberToObject(alert, "alcoholLevel", alcohol_level);
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/drinking", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}

void trigger_drunk_driving_reminder(void)
{
    cJSON *alert = cJSON_CreateObject();
    cJSON_AddStringToObject(alert, "alertType", "drunkDrivingReminder");
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "message", "请注意，不要酒后驾车");
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/drunkDriving", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}

// ========== 上报函数 ==========

void trigger_drinking_monitor_report(int rule_id, const char *time_range)
{
    cJSON *report = cJSON_CreateObject();
    cJSON_AddStringToObject(report, "reportType", "drinkingMonitor");
    cJSON_AddStringToObject(report, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(report, "userName", g_app_config.user_name);
    cJSON_AddNumberToObject(report, "ruleId", rule_id);
    cJSON_AddStringToObject(report, "timeRange", time_range);
    cJSON_AddNumberToObject(report, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(report);
    if (json_string)
    {
        unified_mqtt_publish("/reports/drinking", json_string);
        free(json_string);
    }
    cJSON_Delete(report);
}

void trigger_task_status_report(void)
{
    cJSON *report = cJSON_CreateObject();
    cJSON_AddStringToObject(report, "reportType", "taskStatus");
    cJSON_AddStringToObject(report, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(report, "userName", g_app_config.user_name);

    cJSON *status = cJSON_CreateObject();
    cJSON_AddBoolToObject(status, "inDestinationCity", g_alert_state.in_destination_city);
    cJSON_AddBoolToObject(status, "cardConnected", g_alert_state.card_connected);
    cJSON_AddBoolToObject(status, "inLawEnforcementArea", g_alert_state.in_law_enforcement_area);
    cJSON_AddBoolToObject(status, "inSuspiciousVenue", g_alert_state.in_suspicious_venue);
    cJSON_AddItemToObject(report, "status", status);

    if (g_alert_state.time_synced)
    {
        char time_str[20];
        snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d:%02d",
                 g_alert_state.current_time.year, g_alert_state.current_time.month,
                 g_alert_state.current_time.day, g_alert_state.current_time.hour,
                 g_alert_state.current_time.minute, g_alert_state.current_time.second);
        cJSON_AddStringToObject(report, "currentTime", time_str);
    }

    cJSON_AddNumberToObject(report, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(report);
    if (json_string)
    {
        unified_mqtt_publish("/reports/status", json_string);
        ESP_LOGI(TAG, "上报任务状态");
        free(json_string);
    }
    cJSON_Delete(report);
}

// GPS坐标上报函数
void trigger_gps_location_report(float latitude, float longitude, bool is_valid)
{
    cJSON *report = cJSON_CreateObject();
    cJSON_AddStringToObject(report, "reportType", "gpsLocation");
    cJSON_AddStringToObject(report, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(report, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(report, "userPhone", g_app_config.user_phone);
    cJSON_AddNumberToObject(report, "latitude", latitude);
    cJSON_AddNumberToObject(report, "longitude", longitude);
    cJSON_AddBoolToObject(report, "isValid", is_valid);
    cJSON_AddNumberToObject(report, "timestamp", esp_log_timestamp());

    // 添加当前时间字符串
    current_time_t now;
    if (time_service_get_current_time(&now) == ESP_OK)
    {
        char time_str[20];
        snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d:%02d",
                 now.year, now.month, now.day, now.hour, now.minute, now.second);
        cJSON_AddStringToObject(report, "actualTime", time_str);
    }

    char *json_string = cJSON_PrintUnformatted(report);
    if (json_string)
    {
        ESP_LOGI(TAG, "上报GPS坐标: 纬度=%.6f, 经度=%.6f, 有效=%s",
                 latitude, longitude, is_valid ? "是" : "否");
        unified_mqtt_publish("/reports/gpsLocation", json_string);
        free(json_string);
    }
    cJSON_Delete(report);
}

// 滞留警报触发函数
void trigger_dwell_alert(void)
{
    cJSON *alert = cJSON_CreateObject();
    char bssid_str[18];
    sprintf(bssid_str, "%02x:%02x:%02x:%02x:%02x:%02x",
            g_alert_state.dwell_ap_bssid[0], g_alert_state.dwell_ap_bssid[1],
            g_alert_state.dwell_ap_bssid[2], g_alert_state.dwell_ap_bssid[3],
            g_alert_state.dwell_ap_bssid[4], g_alert_state.dwell_ap_bssid[5]);

    cJSON_AddStringToObject(alert, "alertType", "dwell");
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "message", "设备滞留");
    cJSON_AddStringToObject(alert, "bssid", bssid_str);
    cJSON_AddStringToObject(alert, "ssid", g_alert_state.dwell_ap_ssid);
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/dwell", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}

// 长时间静止警报
void trigger_stationary_alert(void)
{
    cJSON *alert = cJSON_CreateObject();
    if (alert == NULL)
        return;

    cJSON_AddStringToObject(alert, "alertType", "stationary");
    cJSON_AddStringToObject(alert, "terminalId", g_app_config.terminal_id);
    cJSON_AddStringToObject(alert, "userName", g_app_config.user_name);
    cJSON_AddStringToObject(alert, "message", "设备在非静默时段长时间静止");
    cJSON_AddNumberToObject(alert, "durationMin", 30);
    cJSON_AddNumberToObject(alert, "timestamp", esp_log_timestamp());

    char *json_string = cJSON_PrintUnformatted(alert);
    if (json_string)
    {
        unified_mqtt_publish("/alerts/stationary", json_string);
        free(json_string);
    }
    cJSON_Delete(alert);
}