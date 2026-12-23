#include "pwr.h" 
#include "mqtt.h" 
#include "freertos/semphr.h"

#define TAG "PWR_KEY"

// --- 1. 定义事件类型和队列 ---
static QueueHandle_t button_queue = NULL;

// --- 2. 状态变量和定时器 ---
static TimerHandle_t s_pwr_long_press_tmr = NULL;
static volatile bool s_pwr_long_press_fired = false;

// --- 3. 间歇震动相关配置和状态 ---
#define VIBRATION_PULSE_COUNT 3
#define VIBRATION_PULSE_ON_MS 250
#define VIBRATION_PULSE_OFF_MS 150

// 震动状态管理
static volatile bool is_heating_vibration_active = false;
static TimerHandle_t vibration_timer = NULL;
static volatile int current_pulse_count = 0;
static volatile bool pulse_motor_on = false;
static SemaphoreHandle_t vibration_mutex = NULL; // 使用互斥锁保护

// 长按定时器的回调函数
static void pwr_long_press_cb(TimerHandle_t xTimer)
{
    s_pwr_long_press_fired = true;
    button_event_t event = EVENT_PWR_LONG_PRESS;
    xQueueSend(button_queue, &event, 0);
    
    app_event_t central_event = {
        .type = EVENT_TYPE_BUTTON,
        .payload.button_event = event
    };
    xQueueSend(command_queue, &central_event, 0);
}

// 间歇震动定时器回调函数
static void vibration_timer_cb(TimerHandle_t xTimer)
{
    if (xSemaphoreTake(vibration_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        if (is_heating_vibration_active) {
            if (pulse_motor_on) {
                motor_off();
                pulse_motor_on = false;
                current_pulse_count++;
                
                if (current_pulse_count >= VIBRATION_PULSE_COUNT) {
                    is_heating_vibration_active = false;
                    ESP_LOGI(TAG, "间歇震动完成 (%d 次)", VIBRATION_PULSE_COUNT);
                } else {
                    xTimerChangePeriod(vibration_timer, pdMS_TO_TICKS(VIBRATION_PULSE_OFF_MS), 0);
                }
            } else {
                motor_on();
                pulse_motor_on = true;
                xTimerChangePeriod(vibration_timer, pdMS_TO_TICKS(VIBRATION_PULSE_ON_MS), 0);
            }
        }
        xSemaphoreGive(vibration_mutex);
    }
}

// GPIO中断服务函数
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    gpio_num_t pin_num = (gpio_num_t)(uint32_t)arg;
    BaseType_t high_task_woken = pdFALSE;
    button_event_t event;

    if (pin_num == pwr_pin)
    {
        int level = gpio_get_level(pwr_pin);
        if (level == 0) {
            s_pwr_long_press_fired = false;
            xTimerStartFromISR(s_pwr_long_press_tmr, &high_task_woken);
        } else {
            xTimerStopFromISR(s_pwr_long_press_tmr, &high_task_woken);
            if (!s_pwr_long_press_fired)
            {
                event = EVENT_PWR_SHORT_PRESS;
                xQueueSendFromISR(button_queue, &event, &high_task_woken);
                app_event_t central_event = { .type = EVENT_TYPE_BUTTON, .payload.button_event = event };
                xQueueSendFromISR(command_queue, &central_event, &high_task_woken);
            }
        }
    }
    else if (pin_num == key_up)
    {
        int level = gpio_get_level(key_up);
        event = (level == 0) ? EVENT_KEY_UP_PRESSED : EVENT_KEY_UP_RELEASED;
        xQueueSendFromISR(button_queue, &event, &high_task_woken);
        app_event_t central_event = { .type = EVENT_TYPE_BUTTON, .payload.button_event = event };
        xQueueSendFromISR(command_queue, &central_event, &high_task_woken);
    }

    if (high_task_woken) {
        portYIELD_FROM_ISR();
    }
}

// 核心逻辑处理任务
static void button_event_task(void *pvParameters)
{
    button_event_t event;
    while (1)
    {
        if (xQueueReceive(button_queue, &event, portMAX_DELAY) == pdPASS)
        {
            switch (event)
            {
                case EVENT_PWR_SHORT_PRESS:
                    if (is_heating_vibration_running()) {
                        ESP_LOGI(TAG, "PWR键短按，停止间歇震动");
                        stop_heating_vibration();
                    } else {
                        ESP_LOGI(TAG, "PWR键短按，翻转电源状态");
                        int current_level = gpio_get_level(bat_control);
                        gpio_set_level(bat_control, !current_level);
                    }
                    break;
                case EVENT_PWR_LONG_PRESS:
                    ESP_LOGI(TAG, "PWR键长按，执行关机");
                    if (is_heating_vibration_running()) {
                        stop_heating_vibration();
                    }
                    gpio_set_level(bat_control, 0);
                    break;
                case EVENT_KEY_UP_PRESSED:
                    ESP_LOGI(TAG, "UP键按下");
                    motor_on();
                    break;
                case EVENT_KEY_UP_RELEASED:
                    ESP_LOGI(TAG, "UP键松开");
                    if (!is_heating_vibration_running()) {
                        motor_off();
                    }
                    break;
                case EVENT_HEATING_VIBRATION_START:
                    start_heating_vibration();
                    break;
            }
        }
    }
}

// 间歇震动控制函数
void start_heating_vibration(void)
{
    if (is_heating_vibration_running()) {
        ESP_LOGW(TAG, "间歇震动已在进行中");
        return;
    }

    ESP_LOGI(TAG, "启动间歇震动提醒 (模式: %d次 x %dms, 间隔: %dms)", 
             VIBRATION_PULSE_COUNT, VIBRATION_PULSE_ON_MS, VIBRATION_PULSE_OFF_MS);

    if (xSemaphoreTake(vibration_mutex, portMAX_DELAY) == pdTRUE) {
        is_heating_vibration_active = true;
        current_pulse_count = 0;
        pulse_motor_on = true;
        xSemaphoreGive(vibration_mutex);
    }
    
    motor_on();
    xTimerChangePeriod(vibration_timer, pdMS_TO_TICKS(VIBRATION_PULSE_ON_MS), 0);
    xTimerStart(vibration_timer, 0);
}

void stop_heating_vibration(void)
{
    if (xSemaphoreTake(vibration_mutex, portMAX_DELAY) == pdTRUE) {
        is_heating_vibration_active = false;
        pulse_motor_on = false;
        current_pulse_count = 0;
        xSemaphoreGive(vibration_mutex);
    }
    
    xTimerStop(vibration_timer, 0);
    motor_off();
    
    ESP_LOGI(TAG, "间歇震动已停止");
}

esp_err_t notify_start_heating_vibration(void)
{
    if (button_queue == NULL) {
        ESP_LOGE(TAG, "按键队列未初始化");
        return ESP_FAIL;
    }
    
    button_event_t event = EVENT_HEATING_VIBRATION_START;
    if (xQueueSend(button_queue, &event, pdMS_TO_TICKS(100)) == pdTRUE) {
        ESP_LOGI(TAG, "间歇震动启动事件已发送");
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "发送间歇震动启动事件失败");
        return ESP_FAIL;
    }
}

bool is_heating_vibration_running(void)
{
    bool status = false;
    if (xSemaphoreTake(vibration_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        status = is_heating_vibration_active;
        xSemaphoreGive(vibration_mutex);
    }
    return status;
}

// 初始化函数
void pwr_and_key_init(void)
{
    button_queue = xQueueCreate(10, sizeof(button_event_t));
    configASSERT(button_queue != NULL);

    vibration_mutex = xSemaphoreCreateMutex();
    configASSERT(vibration_mutex != NULL);

    gpio_config_t in_conf = {
        .pin_bit_mask = (1ULL << pwr_pin) | (1ULL << key_up),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };
    ESP_ERROR_CHECK(gpio_config(&in_conf));

    gpio_config_t out_conf = {
        .pin_bit_mask = (1ULL << bat_control),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&out_conf));
    ESP_ERROR_CHECK(gpio_set_level(bat_control, 1));

    s_pwr_long_press_tmr = xTimerCreate("PwrLongTmr", pdMS_TO_TICKS(LONG_MS), pdFALSE, NULL, pwr_long_press_cb);
    configASSERT(s_pwr_long_press_tmr != NULL);
    
    vibration_timer = xTimerCreate("VibPulseTmr", pdMS_TO_TICKS(VIBRATION_PULSE_ON_MS), pdFALSE, NULL, vibration_timer_cb);
    configASSERT(vibration_timer != NULL);

    ESP_ERROR_CHECK(gpio_isr_handler_add(pwr_pin, gpio_isr_handler, (void*)pwr_pin));
    ESP_ERROR_CHECK(gpio_isr_handler_add(key_up, gpio_isr_handler, (void*)key_up));

    xTaskCreate(button_event_task, "BtnEventTask", 6144, NULL, 10, NULL);

    is_heating_vibration_active = false;
    pulse_motor_on = false;
    current_pulse_count = 0;

    ESP_LOGI(TAG, "电源和按键管理初始化完成");
}

// Motor控制函数
void motor_init(void)
{
    gpio_config_t out_conf = {
        .pin_bit_mask = (1ULL << motor_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&out_conf));
    ESP_ERROR_CHECK(gpio_set_level(motor_pin, 0));
}

void motor_on(void)
{
    gpio_set_level(motor_pin, 1); 
}

void motor_off(void)
{
    gpio_set_level(motor_pin, 0); 
}