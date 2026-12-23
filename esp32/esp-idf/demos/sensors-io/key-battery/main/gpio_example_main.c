#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <inttypes.h> // 包含此头文件以使用 PRIu32

// 定义GPIO引脚
#define KEY_BAT_GPIO GPIO_NUM_6 // 假设KEY_BAT连接到GPIO4，请根据实际连接修改
#define BAT_CONTROL_GPIO GPIO_NUM_7 // 假设BAT_CONTROL连接到GPIO5，请根据实际连接修改

// 定义日志标签
static const char *TAG = "POWER_CONTROL";

// 定义事件队列，用于在中断和任务之间传递事件
static QueueHandle_t gpio_evt_queue = NULL;

// 定义长按检测的阈值（毫秒）
#define LONG_PRESS_THRESHOLD_MS 3000

// 定义电源状态
typedef enum {
    POWER_OFF,
    POWER_ON
} power_state_t;

static volatile power_state_t current_power_state = POWER_OFF; // 初始为关机状态

// 定时器句柄和相关变量
esp_timer_handle_t long_press_timer = NULL;
volatile bool key_bat_pressed = false; // 标记按键是否被按下

// 中断服务程序
static void IRAM_ATTR gpio_isr_handler(void* arg) {
    uint32_t gpio_num = (uint32_t) arg;
    // 尝试发送到队列，如果队列满，则丢弃（ISR中不应阻塞）
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR(); // 如果有更高优先级的任务被唤醒，进行上下文切换
    }
}

// 长按定时器回调函数
static void long_press_timer_cb(void* arg) {
    // 再次检查按键状态，确保在定时器到期时按键仍然被按下
    if (gpio_get_level(KEY_BAT_GPIO) == 0 && key_bat_pressed) {
        ESP_LOGI(TAG, "Key_BAT long pressed!");

        if (current_power_state == POWER_OFF) {
            // 从关机状态开机
            ESP_LOGI(TAG, "Turning on power...");
            gpio_set_level(BAT_CONTROL_GPIO, 0); // 拉低BAT_CONTROL实现开机
            current_power_state = POWER_ON;
        } else {
            // 从开机状态关机
            ESP_LOGI(TAG, "Turning off power...");
            gpio_set_level(BAT_CONTROL_GPIO, 1); // 拉高BAT_CONTROL实现关机
            current_power_state = POWER_OFF;
        }
        key_bat_pressed = false; // 重置按键状态，防止重复触发
    } else {
        // 如果是短按或长按未达到阈值就释放了，则取消操作
        ESP_LOGI(TAG, "Key_BAT short press or released before long press detected.");
        key_bat_pressed = false; // 重置按键状态
    }
}

// GPIO事件处理任务
static void gpio_task_example(void* arg) {
    uint32_t io_num;
    for (;;) {
        // 等待GPIO事件
        if (xQueueReceive(gpio_evt_queue, &io_num, portMAX_DELAY)) {
            // 打印日志，使用 PRIu32 宏打印 uint32_t 类型
            ESP_LOGI(TAG, "GPIO[%" PRIu32 "] intr, val: %d", io_num, gpio_get_level(io_num));

            if (io_num == KEY_BAT_GPIO) {
                int level = gpio_get_level(io_num);
                if (level == 0) { // 按键按下 (低电平)
                    if (!key_bat_pressed) { // 避免重复启动定时器
                        key_bat_pressed = true;
                        // 启动长按定时器，将毫秒转换为微秒
                        esp_timer_start_once(long_press_timer, LONG_PRESS_THRESHOLD_MS * 1000);
                        ESP_LOGI(TAG, "Key_BAT pressed, starting long press timer.");
                    }
                } else { // 按键释放 (高电平)
                    if (key_bat_pressed) { // 只有在按键被标记为按下状态时才处理释放
                        // 如果在定时器到期前释放了，则停止定时器并取消长按检测
                        esp_timer_stop(long_press_timer);
                        ESP_LOGI(TAG, "Key_BAT released, stopping long press timer.");
                        key_bat_pressed = false; // 重置按键状态

                        // 这里可以处理短按逻辑，如果需要的话
                        if (current_power_state == POWER_ON) {
                             ESP_LOGI(TAG, "Short press detected while on, doing nothing or other action.");
                             // 例如：短按可以显示电量等信息，而不是关机
                        }
                    }
                }
            }
        }
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Starting power control example...");

    // 配置KEY_BAT GPIO为输入，上拉电阻，任何电平变化都触发中断
    gpio_config_t io_conf_key_bat = {};
    io_conf_key_bat.intr_type = GPIO_INTR_ANYEDGE; // 任何电平变化都触发中断（上升沿和下降沿）
    io_conf_key_bat.mode = GPIO_MODE_INPUT;
    io_conf_key_bat.pin_bit_mask = (1ULL << KEY_BAT_GPIO);
    io_conf_key_bat.pull_up_en = GPIO_PULLUP_ENABLE; // 电路图显示有外部上拉，这里可以禁用内部上拉，但为了安全也可以启用
    io_conf_key_bat.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf_key_bat);

    // 配置BAT_CONTROL GPIO为输出，初始电平根据当前状态设置
    gpio_config_t io_conf_bat_control = {};
    io_conf_bat_control.intr_type = GPIO_INTR_DISABLE;
    io_conf_bat_control.mode = GPIO_MODE_OUTPUT;
    io_conf_bat_control.pin_bit_mask = (1ULL << BAT_CONTROL_GPIO);
    io_conf_bat_control.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf_bat_control.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf_bat_control);

    // 初始化BAT_CONTROL电平，假设初始为关机状态，需要高电平来切断供电
    gpio_set_level(BAT_CONTROL_GPIO, 1);

    // 创建GPIO事件队列
    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    if (gpio_evt_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create gpio_evt_queue");
        return;
    }

    // 启动GPIO事件处理任务
    xTaskCreate(gpio_task_example, "gpio_task_example", 4096, NULL, 10, NULL); // 增加任务栈大小

    // 安装GPIO ISR服务
    gpio_install_isr_service(0); // 传入0表示使用默认ISR标志
    // 为KEY_BAT GPIO添加中断处理函数
    gpio_isr_handler_add(KEY_BAT_GPIO, gpio_isr_handler, (void*) KEY_BAT_GPIO);

    // 配置长按定时器
    esp_timer_create_args_t timer_args = {
        .callback = &long_press_timer_cb,
        .name = "long_press_timer"
    };
    esp_timer_create(&timer_args, &long_press_timer);

    // 主循环，这里可以做其他事情
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        // 可以在这里打印当前电源状态或执行其他任务
        // ESP_LOGI(TAG, "Current power state: %s", current_power_state == POWER_ON ? "ON" : "OFF");
    }
}



// #include <stdio.h>
// #include "esp_log.h"
// #include "driver/gpio.h"
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"

// static const char *TAG = "VIBRATION_MOTOR_DEMO";

// #define VIBRATION_MOTOR_GPIO GPIO_NUM_9 // 连接震动模块驱动电路的GPIO引脚

// void app_main(void) {
//     ESP_LOGI(TAG, "Starting Vibration Motor demo");

//     // 配置GPIO为输出模式
//     gpio_config_t io_conf = {};
//     io_conf.intr_type = GPIO_INTR_DISABLE; // 禁用中断
//     io_conf.mode = GPIO_MODE_OUTPUT;       // 设置为输出模式
//     io_conf.pin_bit_mask = (1ULL << VIBRATION_MOTOR_GPIO); // 设置需要配置的GPIO引脚
//     io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE; // 禁用下拉电阻
//     io_conf.pull_up_en = GPIO_PULLUP_DISABLE;     // 禁用上拉电阻
//     gpio_config(&io_conf);

//     while (1) {
//         ESP_LOGI(TAG, "Vibrating for 1 second...");
//         gpio_set_level(VIBRATION_MOTOR_GPIO, 1); // 拉高GPIO，打开震动电机
//         vTaskDelay(pdMS_TO_TICKS(1000));           // 震动1秒

//         ESP_LOGI(TAG, "Stopping vibration for 2 seconds...");
//         gpio_set_level(VIBRATION_MOTOR_GPIO, 0); // 拉低GPIO，关闭震动电机
//         vTaskDelay(pdMS_TO_TICKS(2000));           // 停止2秒
//     }
// }



