#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"

static const char *TAG = "WIFI_SCANNER_DEMO";

// -------------------- 您提供的原始代码（经过微小修改） --------------------

// 敏感SSID检查函数
static bool is_sensitive_ssid(const char* ssid)
{
    if (ssid == NULL) return false;
    
    // 执法机构关键词
    static const char* law_keywords[] = {
        "Police", "police", "POLICE", "公安", "派出所", "交警", "执法", NULL
    };
    
    // 可疑场所关键词
    static const char* venue_keywords[] = {
        "KTV", "ktv", "酒吧", "夜总会", "按摩", "足浴", "娱乐城", "洗浴", "休闲", NULL
    };
    
    // 检查执法机构关键词
    for (int i = 0; law_keywords[i] != NULL; i++) {
        if (strstr(ssid, law_keywords[i]) != NULL) {
            return true;
        }
    }
    
    // 检查可疑场所关键词
    for (int i = 0; venue_keywords[i] != NULL; i++) {
        if (strstr(ssid, venue_keywords[i]) != NULL) {
            return true;
        }
    }
    
    return false;
}

// WiFi扫描任务
// 注意：Wi-Fi初始化已移至app_main
void wifi_scan_task(void *pvParameters)
{
    ESP_LOGI(TAG, "扫描任务启动，开始扫描...");

    // 1. 配置扫描参数 (全信道扫描)
    wifi_scan_config_t scan_config = {
        .ssid = 0,
        .bssid = 0,
        .channel = 0,
        .show_hidden = true
    };

    // 2. 开始扫描，并等待其完成 (阻塞式)
    // esp_wifi_scan_start 是阻塞的，扫描完成后才会返回
    esp_err_t err = esp_wifi_scan_start(&scan_config, true);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi扫描启动失败: %s", esp_err_to_name(err));
        vTaskDelete(NULL); // 失败则删除任务
        return;
    }

    // 3. 获取扫描结果
    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);
    
    if (ap_count == 0) {
        ESP_LOGI(TAG, "未扫描到任何AP");
    } else {
        // 分配内存以存储AP记录
        wifi_ap_record_t *ap_records = (wifi_ap_record_t *)malloc(sizeof(wifi_ap_record_t) * ap_count);
        if (ap_records == NULL) {
            ESP_LOGE(TAG, "内存分配失败");
        } else {
            // 获取AP记录
            ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&ap_count, ap_records));
            ESP_LOGI(TAG, "扫描完成，发现 %d 个AP:", ap_count);
            
            // 遍历并打印结果
            for (int i = 0; i < ap_count; i++) {
                char* ssid = (char *)ap_records[i].ssid;
                int rssi = ap_records[i].rssi;
                
                ESP_LOGI(TAG, "  SSID: %-32s, RSSI: %d", ssid, rssi);
                
                // 检查是否为敏感SSID
                bool is_sensitive = is_sensitive_ssid(ssid);
                
                // Demo中，我们只打印日志，而不是发送到队列
                if (is_sensitive) {
                    ESP_LOGW(TAG, ">>>> 发现敏感Wi-Fi: %s <<<<", ssid);
                }
            }
            free(ap_records); // 释放内存
        }
    }

    // 4. 扫描完成，删除任务
    ESP_LOGI(TAG, "Wi-Fi扫描任务完成，删除自身");
    vTaskDelete(NULL);
}

// 启动Wi-Fi扫描
void start_wifi_scan()
{
    // 创建一个临时任务来执行扫描
    if (xTaskCreate(wifi_scan_task, "wifi_scan_task", 4096, NULL, 5, NULL) != pdTRUE) {
        ESP_LOGE(TAG, "创建Wi-Fi扫描任务失败");
    } else {
        ESP_LOGI(TAG, "Wi-Fi扫描任务已创建");
    }
}

// -------------------- Demo 主函数 --------------------

void app_main(void)
{
    // 1. 初始化NVS (Wi-Fi驱动依赖于此)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. 初始化网络接口
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta(); // 创建默认的STA接口

    // 3. 初始化Wi-Fi底层
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    // 4. 设置Wi-Fi模式为STA
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    
    // 5. 启动Wi-Fi
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi初始化完成。");

    // 延迟一小段时间确保Wi-Fi完全准备好
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 6. 启动扫描任务
    start_wifi_scan();
}