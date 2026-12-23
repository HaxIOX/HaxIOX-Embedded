#include "buzzer.h"

// --- Buzzer Control Functions ---
// 初始化蜂鸣器GPIO
void buzzer_init(void)
{
    gpio_reset_pin(BUZZER_GPIO);
    /* Set the GPIO as a push/pull output mode */
    gpio_set_direction(BUZZER_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_GPIO, 0); // 初始状态确保蜂鸣器关闭
    ESP_LOGI(TAG, "Buzzer GPIO%d initialized.", BUZZER_GPIO);
}

// 开启蜂鸣器
void buzzer_on(void)
{
    gpio_set_level(BUZZER_GPIO, 1);
    // ESP_LOGI(TAG, "Buzzer ON.");
}

// 关闭蜂鸣器
void buzzer_off(void)
{
    gpio_set_level(BUZZER_GPIO, 0);
    // ESP_LOGI(TAG, "Buzzer OFF.");
}

// --- Buzzer Control Task ---
// 蜂鸣器控制任务
void buzzer_control_task(void *arg)
{
    // 蜂鸣器将持续鸣叫，直到 DETECTION_TIMEOUT_MS 毫秒内没有新的检测
    const TickType_t DETECTION_TIMEOUT_MS = pdMS_TO_TICKS(3000); // 检测到无人机信号的超时时间

    for (;;)
    {
        TickType_t current_tick = xTaskGetTickCount();

        // 如果检测到无人机信号的标志为true，并且在设定的超时时间内有新的检测
        if (drone_detected_flag && (current_tick - last_drone_detection_tick) < DETECTION_TIMEOUT_MS)
        {
            buzzer_on();                       // 开启蜂鸣器
            vTaskDelay(BUZZER_ON_DURATION_MS); // 鸣叫指定时长

            buzzer_off();                       // 关闭蜂鸣器
            vTaskDelay(BUZZER_OFF_DURATION_MS); // 间隔指定时长
        }
        else
        {
            // 如果没有检测到无人机信号，或者已经超过了超时时间
            buzzer_off();                   // 确保蜂鸣器关闭
            drone_detected_flag = false;    // 重置标志，等待下一次检测
            vTaskDelay(pdMS_TO_TICKS(100)); // 短暂延时，避免空转占用CPU
        }
    }
}
void buzzer_control_task_create(void)
{
    xTaskCreate(buzzer_control_task, "buzzer_control_task", 2048, NULL, 6, NULL);
}
