#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h> // For toupper

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi_types.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "common.h"
// 引入 cJSON 库
#include "cJSON.h"

// --- Common TAG ---
const char *TAG = "DRONE_DETECTOR_COMBO";
// --- Global Flag for Drone Detection ---
// 用于指示是否检测到无人机信号的全局标志
volatile bool drone_detected_flag = false;
// 用于记录最后一次检测到无人机信号的时间
TickType_t last_drone_detection_tick = 0;

// --- WiFi Sniffer Configuration ---
QueueHandle_t pkt_queue;

// --- Main Application ---
void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Drone Detection Combo Application Starting...");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Initialize UARTs
    init_uart();
    init_uart2();
    buzzer_init();
    // Initialize Wi-Fi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Create Wi-Fi packet queue
    pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
    if (!pkt_queue)
    {
        ESP_LOGE(TAG, "Failed to create packet queue for Wi-Fi sniffer");
        return;
    }

    // Set promiscuous mode for Wi-Fi
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));

    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT // Only capture management frames (where beacons reside)
    };
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

    // Create tasks
    xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 12, NULL);
    xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
    xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
    xTaskCreate(buzzer_control_task, "buzzer_control_task", 2048, NULL, 6, NULL); // 创建蜂鸣器
}
