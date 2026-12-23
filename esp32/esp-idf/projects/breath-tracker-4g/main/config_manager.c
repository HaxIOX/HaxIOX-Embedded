#include "config_manager.h"
#include "esp_log.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "CONFIG_MANAGER";

// 全局配置变量实例
app_config_t g_app_config = {0};
bool g_config_loaded = false;
QueueHandle_t alert_queue = NULL;

esp_err_t config_manager_init(void)
{
    ESP_LOGI(TAG, "config_manager_init");

    // 创建警报事件队列
    if (alert_queue == NULL)
    {
        alert_queue = xQueueCreate(15, sizeof(alert_event_t));
        if (alert_queue == NULL)
        {
            ESP_LOGE(TAG, "创建警报队列失败");
            return ESP_FAIL;
        }
        ESP_LOGI(TAG, "警报队列创建成功");
    }

    // 清空配置结构体
    memset(&g_app_config, 0, sizeof(g_app_config));
    g_config_loaded = false;

    // 设置默认值
    strcpy(g_app_config.terminal_id, "T001");

    return ESP_OK;
}

// config_manager.c

esp_err_t config_manager_parse_json(const char *json_string)
{

    if (json_string == NULL)
    {
        ESP_LOGE(TAG, "JSON字符串为null");
        return ESP_ERR_INVALID_ARG;
    }

    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL)
    {
        ESP_LOGE(TAG, "JSON解析失败");
        return ESP_FAIL;
    }

    cJSON *item;

    item = cJSON_GetObjectItem(root, "terminalId");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.terminal_id, item->valuestring, sizeof(g_app_config.terminal_id) - 1);
    }
    item = cJSON_GetObjectItem(root, "userName");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.user_name, item->valuestring, sizeof(g_app_config.user_name) - 1);
    }
    item = cJSON_GetObjectItem(root, "userPhone");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.user_phone, item->valuestring, sizeof(g_app_config.user_phone) - 1);
    }
    item = cJSON_GetObjectItem(root, "emergencyContact");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.emergency_contact, item->valuestring, sizeof(g_app_config.emergency_contact) - 1);
    }
    item = cJSON_GetObjectItem(root, "departureDateTime");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.departure_time, item->valuestring, sizeof(g_app_config.departure_time) - 1);
    }
    item = cJSON_GetObjectItem(root, "returnDateTime");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.return_time, item->valuestring, sizeof(g_app_config.return_time) - 1);
    }
    item = cJSON_GetObjectItem(root, "remark");
    if (cJSON_IsString(item) && item->valuestring != NULL)
    {
        strncpy(g_app_config.remark, item->valuestring, sizeof(g_app_config.remark) - 1);
    }

    // 1. 目的地管理配置
    cJSON *dest_mgmt = cJSON_GetObjectItem(root, "destinationManagement");
    if (dest_mgmt != NULL)
    {
        item = cJSON_GetObjectItem(dest_mgmt, "enabled");
        g_app_config.destination_mgmt.enabled = cJSON_IsTrue(item);
        item = cJSON_GetObjectItem(dest_mgmt, "city");
        if (cJSON_IsString(item) && item->valuestring != NULL)
        {
            strncpy(g_app_config.destination_mgmt.city, item->valuestring, sizeof(g_app_config.destination_mgmt.city) - 1);
        }
        item = cJSON_GetObjectItem(dest_mgmt, "arrivalDateTime");
        if (cJSON_IsString(item) && item->valuestring != NULL)
        {
            strncpy(g_app_config.destination_mgmt.arrival_time, item->valuestring, sizeof(g_app_config.destination_mgmt.arrival_time) - 1);
        }
        item = cJSON_GetObjectItem(dest_mgmt, "departureDateTime");
        if (cJSON_IsString(item) && item->valuestring != NULL)
        {
            strncpy(g_app_config.destination_mgmt.departure_time, item->valuestring, sizeof(g_app_config.destination_mgmt.departure_time) - 1);
        }
    }

    // 2. 卡片脱离预警配置
    cJSON *card_detach = cJSON_GetObjectItem(root, "cardDetachAlert");
    if (card_detach != NULL)
    {
        item = cJSON_GetObjectItem(card_detach, "enabled");
        g_app_config.card_detach.enabled = cJSON_IsTrue(item);
        item = cJSON_GetObjectItem(card_detach, "disconnectTimeout");
        if (cJSON_IsNumber(item))
            g_app_config.card_detach.disconnect_timeout = item->valueint;
        item = cJSON_GetObjectItem(card_detach, "station_timeout");
        if (cJSON_IsNumber(item))
            g_app_config.card_detach.station_timeout = item->valueint;

        // [FIX] 解析简化后的 "silentPeriod" 字符串，而不是 "silentExcludePeriods" 数组
        // item = cJSON_GetObjectItem(card_detach, "silentPeriod");
        // if (cJSON_IsString(item) && item->valuestring != NULL)
        // {
        //     strncpy(g_app_config.card_detach.silent_period, item->valuestring, sizeof(g_app_config.card_detach.silent_period) - 1);
        // }
    }

    // 3. 执法机构场所预警配置
    // cJSON *law_enforcement = cJSON_GetObjectItem(root, "lawEnforcementAlert");
    // if (law_enforcement != NULL)
    // {
    //     item = cJSON_GetObjectItem(law_enforcement, "enabled");
    //     g_app_config.law_enforcement.enabled = cJSON_IsTrue(item);
    //     item = cJSON_GetObjectItem(law_enforcement, "stayTimeout");
    //     if (cJSON_IsNumber(item))
    //         g_app_config.law_enforcement.stay_timeout = item->valueint;
    // }

    // 4. 可疑场所预警配置
    // cJSON *suspicious_venue = cJSON_GetObjectItem(root, "suspiciousVenueAlert");
    // if (suspicious_venue != NULL)
    // {
    //     item = cJSON_GetObjectItem(suspicious_venue, "enabled");
    //     g_app_config.suspicious_venue.enabled = cJSON_IsTrue(item);
    //     item = cJSON_GetObjectItem(suspicious_venue, "stayTimeout");
    //     if (cJSON_IsNumber(item))
    //         g_app_config.suspicious_venue.stay_timeout = item->valueint;
    // }

    // 5. 酒驾防范配置
    cJSON *drunk_driving = cJSON_GetObjectItem(root, "drunkDrivingPrevention");
    if (drunk_driving != NULL)
    {
        item = cJSON_GetObjectItem(drunk_driving, "enabled");
        g_app_config.drunk_driving.enabled = cJSON_IsTrue(item);
        item = cJSON_GetObjectItem(drunk_driving, "reminderInterval");
        if (cJSON_IsNumber(item))
            g_app_config.drunk_driving.reminder_interval = item->valueint;
    }

    // 6. 饮酒监控配置
    cJSON *drinking_monitor = cJSON_GetObjectItem(root, "drinkingMonitorAlert");
    if (drinking_monitor != NULL)
    {
        item = cJSON_GetObjectItem(drinking_monitor, "enabled");
        g_app_config.drinking_monitor.enabled = cJSON_IsTrue(item);

        cJSON *monitor_rules = cJSON_GetObjectItem(drinking_monitor, "monitorRules");
        if (cJSON_IsArray(monitor_rules))
        {
            int rule_count = cJSON_GetArraySize(monitor_rules);
            if (rule_count > 3)
                rule_count = 3;
            g_app_config.drinking_monitor.rule_count = rule_count;

            for (int i = 0; i < rule_count; i++)
            {
                cJSON *rule = cJSON_GetArrayItem(monitor_rules, i);
                if (rule != NULL)
                {
                    // [FIX] 解析 "timeRange" 字符串，而不是 "startTime" 和 "endTime"
                    item = cJSON_GetObjectItem(rule, "timeRange");
                    if (cJSON_IsString(item) && item->valuestring != NULL)
                    {
                        strncpy(g_app_config.drinking_monitor.rules[i].time_range, item->valuestring, sizeof(g_app_config.drinking_monitor.rules[i].time_range) - 1);
                    }
                    item = cJSON_GetObjectItem(rule, "frequency");
                    if (cJSON_IsNumber(item))
                        g_app_config.drinking_monitor.rules[i].frequency = item->valueint;
                }
            }
        }
    }

     // 7. WiFi AP 滞留警报配置
    cJSON *wifi_ap_alert = cJSON_GetObjectItem(root, "wifiApAlert");
    if (wifi_ap_alert != NULL)
    {
        item = cJSON_GetObjectItem(wifi_ap_alert, "enabled");
        g_app_config.wifi_ap_alert.enabled = cJSON_IsTrue(item);
        
        item = cJSON_GetObjectItem(wifi_ap_alert, "bondtime");
        if (cJSON_IsNumber(item)) {
            g_app_config.wifi_ap_alert.bond_time_min = item->valueint;
        }
    }

    cJSON_Delete(root);
    g_config_loaded = true;
    ESP_LOGI(TAG, "配置解析完成，配置已生效");
    return ESP_OK;
}

void config_manager_print_config(void)
{
    ESP_LOGI(TAG, "=== 当前配置信息 ===");
    ESP_LOGI(TAG, "终端ID: %s", g_app_config.terminal_id);
    ESP_LOGI(TAG, "用户: %s (%s)", g_app_config.user_name, g_app_config.user_phone);
    ESP_LOGI(TAG, "紧急联系: %s", g_app_config.emergency_contact);
    ESP_LOGI(TAG, "出发时间: %s", g_app_config.departure_time);
    ESP_LOGI(TAG, "返回时间: %s", g_app_config.return_time);
    ESP_LOGI(TAG, "备注: %s", g_app_config.remark);

    if (g_app_config.destination_mgmt.enabled)
    {
        ESP_LOGI(TAG, "目的地管理: 启用");
        ESP_LOGI(TAG, "  城市: %s", g_app_config.destination_mgmt.city);
        ESP_LOGI(TAG, "  计划到达: %s", g_app_config.destination_mgmt.arrival_time);
        ESP_LOGI(TAG, "  计划离开: %s", g_app_config.destination_mgmt.departure_time);
    }
    else
    {
        ESP_LOGI(TAG, "目的地管理: 禁用");
    }

    if (g_app_config.card_detach.enabled)
    {
        ESP_LOGI(TAG, "卡片脱离预警: 启用");
        ESP_LOGI(TAG, "  断开超时: %d秒", g_app_config.card_detach.disconnect_timeout);
        // ESP_LOGI(TAG, "  静默超时: %d秒", g_app_config.card_detach.station_timeout);
        // // [FIX] 直接打印简化后的 silent_period 字符串
        // ESP_LOGI(TAG, "  静默时段: %s", g_app_config.card_detach.silent_period);
    }
    else
    {
        ESP_LOGI(TAG, "卡片脱离预警: 禁用");
    }

    if (g_app_config.law_enforcement.enabled)
    {
        ESP_LOGI(TAG, "执法机构预警: 启用 (停留%d分钟)", g_app_config.law_enforcement.stay_timeout);
    }
    else
    {
        ESP_LOGI(TAG, "执法机构预警: 禁用");
    }

    if (g_app_config.suspicious_venue.enabled)
    {
        ESP_LOGI(TAG, "可疑场所预警: 启用 (停留%d分钟)", g_app_config.suspicious_venue.stay_timeout);
    }
    else
    {
        ESP_LOGI(TAG, "可疑场所预警: 禁用");
    }

    if (g_app_config.drunk_driving.enabled)
    {
        ESP_LOGI(TAG, "酒驾防范: 启用 (提醒间隔%d分钟)", g_app_config.drunk_driving.reminder_interval);
    }
    else
    {
        ESP_LOGI(TAG, "酒驾防范: 禁用");
    }

    if (g_app_config.drinking_monitor.enabled)
    {
        ESP_LOGI(TAG, "饮酒监控: 启用 (%d个规则)", g_app_config.drinking_monitor.rule_count);
        for (int i = 0; i < g_app_config.drinking_monitor.rule_count; i++)
        {
            // [FIX] 打印合并后的 time_range 字符串
            ESP_LOGI(TAG, "  规则%d: %s 每%d分钟", i + 1,
                     g_app_config.drinking_monitor.rules[i].time_range,
                     g_app_config.drinking_monitor.rules[i].frequency);
        }
    }
    else
    {
        ESP_LOGI(TAG, "饮酒监控: 禁用");
    }
 if (g_app_config.wifi_ap_alert.enabled)
    {
        ESP_LOGI(TAG, "滞留警报: 启用 (绑定超时%d分钟)", g_app_config.wifi_ap_alert.bond_time_min);
    }
    else
    {
        ESP_LOGI(TAG, "滞留警报: 禁用");
    }
    ESP_LOGI(TAG, "==================");
}