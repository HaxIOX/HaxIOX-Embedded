#include "wifi_scanner.h"
#include "config_manager.h"
#include <string.h>

static const char *TAG = "WIFI_SCANNER";

// 敏感SSID检查函数
// static bool is_sensitive_ssid(const char* ssid)
// {
//     if (ssid == NULL) return false;

//     // 执法机构关键词
//     static const char* law_keywords[] = {
//         "Police", "police", "POLICE", "公安", "派出所", "交警", "执法", NULL
//     };

//     // 可疑场所关键词
//     static const char* venue_keywords[] = {
//         "KTV", "ktv", "酒吧", "夜总会", "按摩", "足浴", "娱乐城", "洗浴", "休闲", NULL
//     };

//     // 检查执法机构关键词
//     for (int i = 0; law_keywords[i] != NULL; i++) {
//         if (strstr(ssid, law_keywords[i]) != NULL) {
//             return true;
//         }
//     }

//     // 检查可疑场所关键词
//     for (int i = 0; venue_keywords[i] != NULL; i++) {
//         if (strstr(ssid, venue_keywords[i]) != NULL) {
//             return true;
//         }
//     }

//     return false;
// }
void wifi_service_init(void)
{
    ESP_LOGI(TAG, "Initializing WiFi service...");
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // 这个函数只应在系统启动时调用一次
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    // ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "WiFi service started successfully.");
}
// WiFi扫描任务
void wifi_scan_task(void *pvParameters)
{
    ESP_LOGI(TAG, "开始执行Wi-Fi扫描...");

    // // 1. 初始化Wi-Fi底层
    // wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    // ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    // ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    // ESP_ERROR_CHECK(esp_wifi_start());

    // 2. 配置扫描参数 (全信道扫描)
    wifi_scan_config_t scan_config = {
        .ssid = 0,
        .bssid = 0,
        .channel = 0,
        .show_hidden = true};

    // 3. 开始扫描，并等待其完成 (阻塞式)
    if (esp_wifi_scan_start(&scan_config, true) != ESP_OK)
    {
        ESP_LOGE(TAG, "Wi-Fi扫描启动失败");
        esp_wifi_stop();
        esp_wifi_deinit();
        vTaskDelete(NULL);
        return;
    }

    // 4. 获取扫描结果
    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);

    if (ap_count == 0)
    {
        ESP_LOGI(TAG, "未扫描到任何AP");
    }
    else
    {
        wifi_ap_record_t *ap_records = (wifi_ap_record_t *)malloc(sizeof(wifi_ap_record_t) * ap_count);
        if (ap_records)
        {
            ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&ap_count, ap_records));

            int max_rssi = -100;
            int strongest_ap_index = -1;

            ESP_LOGI(TAG, "扫描到 %d 个AP，正在寻找信号最强...", ap_count);
            for (int i = 0; i < ap_count; i++)
            {
                ESP_LOGD(TAG, "  SSID: %s, BSSID: %02x:%02x:%02x:%02x:%02x:%02x, RSSI: %d",
                         ap_records[i].ssid, ap_records[i].bssid[0], ap_records[i].bssid[1],
                         ap_records[i].bssid[2], ap_records[i].bssid[3], ap_records[i].bssid[4],
                         ap_records[i].bssid[5], ap_records[i].rssi);
                if (ap_records[i].rssi > max_rssi)
                {
                    max_rssi = ap_records[i].rssi;
                    strongest_ap_index = i;
                }
            }

            // 只发送最强 AP 的信息
            if (strongest_ap_index != -1 && alert_queue != NULL)
            {
                wifi_ap_record_t *strongest_ap = &ap_records[strongest_ap_index];

                ESP_LOGI(TAG, "信号最强的AP是: %s (RSSI: %d)", (char *)strongest_ap->ssid, strongest_ap->rssi);

                alert_event_t wifi_event = {
                    .type = ALERT_EVENT_WIFI_SCAN_RESULT,
                    .payload.wifi_result = {
                        .rssi = strongest_ap->rssi}};

                // 复制 SSID 和 BSSID
                strncpy(wifi_event.payload.wifi_result.ssid, (char *)strongest_ap->ssid,
                        sizeof(wifi_event.payload.wifi_result.ssid) - 1);
                wifi_event.payload.wifi_result.ssid[sizeof(wifi_event.payload.wifi_result.ssid) - 1] = '\0';

                memcpy(wifi_event.payload.wifi_result.bssid, strongest_ap->bssid, sizeof(strongest_ap->bssid));

                if (xQueueSend(alert_queue, &wifi_event, pdMS_TO_TICKS(100)) == pdTRUE)
                {
                    ESP_LOGI(TAG, "已将最强AP信息发送到警报队列");
                }
                else
                {
                    ESP_LOGW(TAG, "发送最强AP信息失败，队列已满");
                }
            }

            free(ap_records);
        }
    }
    // 5. 释放资源并删除任务
    // esp_wifi_stop();
    // esp_wifi_deinit(); // 注意：如果其他地方还需要用Wi-Fi，不能deinit
    ESP_LOGI(TAG, "Wi-Fi扫描任务完成，删除自身");
    vTaskDelete(NULL);
}

// 启动Wi-Fi扫描（由警报管理器调用）
void start_wifi_scan()
{
    // 创建一个临时任务来执行扫描
    if (xTaskCreate(wifi_scan_task, "wifi_scan_task", 4096*2, NULL, 5, NULL) != pdTRUE)
    {
        ESP_LOGE(TAG, "创建Wi-Fi扫描任务失败");
    }
    else
    {
        ESP_LOGI(TAG, "Wi-Fi扫描任务已启动");
    }
}