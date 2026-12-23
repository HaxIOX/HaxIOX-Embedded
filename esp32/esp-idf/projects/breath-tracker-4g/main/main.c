#include "mqtt.h"
#include "spi_mas.h"
#include "pwr.h"
#include "gm_502b.h"
#include "imu.h"
#include "eg800k.h"
#include "config_manager.h"
#include "alert_manager.h"
#include "wifi_scanner.h"
#include "ble_scanner.h"
#include "nvs_flash.h" 
static const char *TAG = "MAIN";
#define USE_4G_MQTT 1 




void app_main(void)
{
    ESP_LOGI(TAG, "=======================================");
    ESP_LOGI(TAG, "[APP] starting........");
    ESP_LOGI(TAG, "[APP] IDF版本: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "=======================================");
        esp_err_t ret = nvs_flash_init(); // 检查这行代码是否存在
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    pwr_and_key_init();
        wifi_service_init();
    spi_master_init();
    gm_502b_init();
    // gm_502b_power_on();
    // gm502b_calibrate_r0();
    // gm_502b_power_off();
    sf6025_init();
    ESP_ERROR_CHECK(icm42688_init());
    motor_init();
    
    if (sensor_control_queue == NULL) {
        ESP_LOGE(TAG, "传感器管理器初始化失败，系统无法继续运行");
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(500));
    config_manager_init();
    alert_manager_init();

#if USE_4G_MQTT == 1
    ESP_LOGI(TAG, "启动4G MQTT模式");
    mqtt_init_4g();
#else
    ESP_LOGI(TAG, "启动WiFi MQTT模式");
    mqtt_init_wifi();
#endif
    if (command_queue == NULL) {
        ESP_LOGE(TAG, "MQTT或指令队列初始化失败，系统无法继续运行");
        return;
    }
    
    if (alert_queue == NULL) {
        ESP_LOGE(TAG, "警报队列初始化失败，请检查config_manager_init()");
        return;
    }
    
    ESP_LOGI(TAG, "启动数据发布任务");
    // xTaskCreate(data_publish_task, "data_pub", 3072, NULL, 4, NULL);

     start_ble_scan();
    ESP_LOGI(TAG, "系统启动完成");
    
    // ESP_LOGI(TAG, "=== 启动摘要 ===");
    // ESP_LOGI(TAG, "网络模式: %s", USE_4G_MQTT ? "4G MQTT" : "WiFi MQTT");
    // ESP_LOGI(TAG, "配置状态: %s", g_config_loaded ? "已加载" : "等待配置");
    // ESP_LOGI(TAG, "自由内存: %d bytes", esp_get_free_heap_size());
    // ESP_LOGI(TAG, "配置主题: /terminals/T001/config/set");
    // ESP_LOGI(TAG, "警报主题: /alerts/{destination,cardDetach,venue,drinking}");
    // ESP_LOGI(TAG, "支持功能: 时间管理、目的地监控、卡片脱离、场所预警、饮酒监控");
    // ESP_LOGI(TAG, "==============");
    // ESP_LOGI(TAG, "等待配置下发...");
    while (1) {
        vTaskDelay(60000 / portTICK_PERIOD_MS); // 60秒间隔
        
        // ESP_LOGI(TAG, "[状态] 配置:%s, 内存:%d, 传输:%s", 
        //          g_config_loaded ? "已配置" : "未配置",
        //          esp_get_free_heap_size(),
        //          current_mqtt_transport == MQTT_TRANSPORT_WIFI ? "WiFi" : "4G");
        
        // 时间同步检查 - 每小时同步一次
        if (!g_alert_state.time_synced || 
            (esp_log_timestamp() - g_alert_state.last_time_sync) > 3600000) {
            ESP_LOGI(TAG, "请求时间同步");
            eg800k_get_current_time();
        }
    }
}