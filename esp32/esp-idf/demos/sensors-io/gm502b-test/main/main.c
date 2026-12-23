#include "gm_502b.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "系统启动...");
    
    // 上电后先拉高IO9，拉低IO7进行开机
    gpio_config_t boot_io_conf = {
        .pin_bit_mask = ((1ULL << GPIO_NUM_9) | (1ULL << GPIO_NUM_7)),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&boot_io_conf);
    
    gpio_set_level(GPIO_NUM_9, 1);  // 拉高IO9
    gpio_set_level(GPIO_NUM_7, 0);  // 拉低IO7
    ESP_LOGI(TAG, "开机信号已发送: IO9=HIGH, IO7=LOW");
    
    vTaskDelay(pdMS_TO_TICKS(100));  // 等待开机信号稳定
    
    // 初始化传感器
    gm_502b_init();
    
    // 打开传感器电源
    gm_502b_power_on();

    // 等待传感器预热（建议至少60秒）
    ESP_LOGI(TAG, "传感器预热中，请等待60秒...");
    vTaskDelay(pdMS_TO_TICKS(60000));
    
    // 可选：如果需要重新校准R0（在清洁空气环境中）
    ESP_LOGI(TAG, "开始R0校准...");
    gm_502b_calibrate_r0();
    
    // 创建读取任务
    xTaskCreate(gm_502b_reading_task, "gm_502b_read", 4096, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "系统启动完成，开始检测酒精浓度");
}