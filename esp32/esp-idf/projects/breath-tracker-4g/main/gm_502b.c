#include "gm_502b.h"
#include "pwr.h"
#include "mqtt.h"
#include <math.h>
#include "nvs_flash.h"
#include "nvs.h"
static const char *TAG = "GM-502B";

/* ================== 传感器模型与参数 ================== */
static const float VCC_MV = 3300.0f;
static const float RL_OHM = 20000.0f;
static float R0 = -1.0f; // R0阻值, -1.0f 表示未标定
#define R0_CALIBRATION_SAMPLES 20
#define R0_CALIBRATION_DISCARD 5
static const float FIT_K = 1.1174f;
static const float FIT_A = -2.1869f;
#define MAX_PPM_OUTPUT 500.0f
#define SMA_WINDOW_SIZE 8
static int sma_buffer[SMA_WINDOW_SIZE] = {0};
static int sma_sum = 0, sma_idx = 0, sma_count = 0;
/* ========================================================== */

// 全局/静态变量
QueueHandle_t sensor_control_queue = NULL;
TimerHandle_t sensor_warmup_timer = NULL;
static TaskHandle_t data_upload_task_handle = NULL;
static sensor_state_t current_sensor_state = SENSOR_STATE_OFF;
static volatile bool sf6025_airflow_detected = false;
static volatile bool sf6025_last_state = false;
static int s_peak_alcohol_level_ppm = 0;
static int s_blow_count = 0;

// ADC 相关句柄
static adc_oneshot_unit_handle_t adc1_handle = NULL;
static adc_cali_handle_t adc1_cali_handle = NULL;
static bool adc_calibration_ok = false;

static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle);
static void example_adc_calibration_deinit(adc_cali_handle_t handle);
static void IRAM_ATTR sf6025_isr_handler(void *arg);
static int sma_filter_update(int new_value);
/* ================================================================ */
static volatile bool s_upload_task_should_stop = false;
#define NVS_NAMESPACE "sensor_cali"
#define NVS_R0_KEY "gm502b_r0"
static esp_err_t save_r0_to_nvs(float r0_value);
static esp_err_t load_r0_from_nvs(void);
#define R0_UPDATE_THRESHOLD 0.25f // R0更新误差范围
#define R0_PLAUSIBLE_MIN 9000.0f // 合理范围下限 (9kΩ)
#define R0_PLAUSIBLE_MAX 60000.0f
#define R0_FALLBACK_VALUE 50000.0f//50K

void gm_502b_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << GM_502B_PWR_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE};
    gpio_config(&io_conf);
    gm_502b_power_off();

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .atten = EXAMPLE_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, GM_502B_ADC_CHANNEL, &config));

    adc_calibration_ok = example_adc_calibration_init(
        ADC_UNIT_1,
        GM_502B_ADC_CHANNEL,
        EXAMPLE_ADC_ATTEN,
        &adc1_cali_handle);
    load_r0_from_nvs();
    ESP_LOGI(TAG, "GM-502B初始化完成");

    sensor_control_queue = xQueueCreate(10, sizeof(gm_control_msg_t));
    if (sensor_control_queue == NULL)
    {
        ESP_LOGE(TAG, "创建传感器控制队列失败");
        return;
    }

    sensor_warmup_timer = xTimerCreate("SensorWarmup", pdMS_TO_TICKS(30000 * 2 * 1), pdFALSE, (void *)0, warmup_timer_callback); // 预热1分钟
    if (sensor_warmup_timer == NULL)
    {
        ESP_LOGE(TAG, "创建预热定时器失败");
        return;
    }

    if (xTaskCreate(gm502b_control_task, "gm502b_ctrl", 4096, NULL, 5, NULL) != pdPASS)
    {
        ESP_LOGE(TAG, "创建传感器控制任务失败");
    }
}

void sf6025_init(void)
{
    gpio_config_t sf6025_conf = {
        .pin_bit_mask = (1ULL << SF6025_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE};
    ESP_ERROR_CHECK(gpio_config(&sf6025_conf));

    sf6025_airflow_detected = gpio_get_level(SF6025_PIN);
    sf6025_last_state = sf6025_airflow_detected;

    ESP_LOGI(TAG, "SF6025初始状态: %s", sf6025_airflow_detected ? "有气流" : "无气流");

    if (gpio_isr_handler_add(SF6025_PIN, sf6025_isr_handler, (void *)SF6025_PIN) != ESP_OK)
    {
        ESP_LOGE(TAG, "注册SF6025中断处理函数失败");
        return;
    }
    ESP_LOGI(TAG, "SF6025气流传感器初始化完成");
}

static void IRAM_ATTR sf6025_isr_handler(void *arg)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    bool current_state = gpio_get_level(SF6025_PIN);

    if (current_state != sf6025_last_state)
    {
        sf6025_airflow_detected = current_state;
        sf6025_last_state = current_state;

        gm_control_msg_t msg = {
            .cmd_type = current_state ? SENSOR_CMD_AIRFLOW_DETECTED : SENSOR_CMD_AIRFLOW_STOPPED,
            .param = 0};
        xQueueSendFromISR(sensor_control_queue, &msg, &xHigherPriorityTaskWoken);
    }
    if (xHigherPriorityTaskWoken)
    {
        portYIELD_FROM_ISR();
    }
}

static int sma_filter_update(int new_value)
{
    sma_sum -= sma_buffer[sma_idx];
    sma_buffer[sma_idx] = new_value;
    sma_sum += new_value;
    sma_idx = (sma_idx + 1) % SMA_WINDOW_SIZE;
    if (sma_count < SMA_WINDOW_SIZE)
    {
        sma_count++;
    }
    return sma_sum / sma_count;
}
/* [新增] 保存R0值到NVS */
static esp_err_t save_r0_to_nvs(float r0_value)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "NVS 打开失败 (%s)", esp_err_to_name(err));
        return err;
    }
    err = nvs_set_blob(my_handle, NVS_R0_KEY, &r0_value, sizeof(r0_value));
    if (err == ESP_OK)
    {
        err = nvs_commit(my_handle);
        if (err == ESP_OK)
        {
            ESP_LOGI(TAG, "成功将R0值 (%.1f) 保存到NVS", r0_value);
        }
    }
    nvs_close(my_handle);
    return err;
}

static esp_err_t load_r0_from_nvs(void)
{
    nvs_handle_t my_handle;
    esp_err_t err;

    // 尝试以读写模式打开，以便后续可能需要删除
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "NVS 打开失败 (%s)", esp_err_to_name(err));
        return err;
    }

    float loaded_r0 = -1.0f;
    size_t required_size = sizeof(loaded_r0);
    err = nvs_get_blob(my_handle, NVS_R0_KEY, &loaded_r0, &required_size);

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "成功从NVS加载历史R0值: %.1f Ω", loaded_r0);
        R0 = loaded_r0;
        if (loaded_r0 >= R0_PLAUSIBLE_MIN && loaded_r0 <= R0_PLAUSIBLE_MAX)
        {
            ESP_LOGI(TAG, "历史R0值在合理范围内，予以采纳");
            R0 = loaded_r0;
        }
        else
        {
            ESP_LOGE(TAG, "历史R0值 (%.1f) 超出合理范围，予以丢弃并从NVS中删除!", loaded_r0);
            R0 = -1.0f;

            // [修改] 从NVS中删除无效的键值对
            esp_err_t erase_err = nvs_erase_key(my_handle, NVS_R0_KEY);
            if (erase_err == ESP_OK)
            {
                nvs_commit(my_handle); // 提交删除操作
                ESP_LOGI(TAG, "已从NVS中删除无效R0值");
            }
            else
            {
                ESP_LOGE(TAG, "从NVS删除R0值失败 (%s)", esp_err_to_name(erase_err));
            }
            err = ESP_FAIL;
        }
    }
    else if (err == ESP_ERR_NVS_NOT_FOUND)
    {
        ESP_LOGI(TAG, "NVS中无R0值，保持未标定状态");
        R0 = -1.0f;
    }
    else
    {
        ESP_LOGW(TAG, "从NVS读取R0时发生错误 (%s)", esp_err_to_name(err));
        R0 = -1.0f;
    }

    nvs_close(my_handle);
    return err;
}
void gm502b_calibrate_r0(void)
{
    ESP_LOGI(TAG, "开始R0自动标定...");
    long long total_vout = 0;
    int valid_samples = 0;
    int vout = 0;
    for (int i = 0; i < R0_CALIBRATION_SAMPLES; i++)
    {
        vout = gm_502b_read_voltage();
        if (i >= R0_CALIBRATION_DISCARD)
        {
            total_vout += vout;
            valid_samples++;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    if (valid_samples > 0)
    {
        float avg_vout = (float)total_vout / valid_samples;
        float new_r0 = RL_OHM * (VCC_MV - avg_vout) / avg_vout;
        ESP_LOGI(TAG, "标定完成: 计算出的新 R0=%.1f Ω, voltage: %d", new_r0, vout);
        ESP_LOGW(TAG, "【调试模式】跳过范围判断，直接采纳新R0值。");
        R0 = new_r0;
        save_r0_to_nvs(R0); // 将获取到的值直接保存
        // if (new_r0 < R0_PLAUSIBLE_MIN || new_r0 > R0_PLAUSIBLE_MAX)
        // {
        //     ESP_LOGE(TAG, "新R0值 (%.1f) 超出合理范围，本次标定无效", new_r0);
        //     //     R0 = R0_FALLBACK_VALUE;
        //     // ESP_LOGW(TAG, "使用默认R0: %.1f", R0);

        //     return;
        // }

        // // 如果当前R0有效，就用它；如果无效（例如-1.0f），就用安全的备用值
        // float old_r0_for_comparison = gm502b_is_calibrated() ? R0 : R0_FALLBACK_VALUE;

        // ESP_LOGI(TAG, "将与基准值 %.1f 进行比较", old_r0_for_comparison);

        // // 使用选择好的基准值进行相对比较
        // if (fabs(new_r0 - old_r0_for_comparison) / old_r0_for_comparison < R0_UPDATE_THRESHOLD)
        // {
        //     ESP_LOGI(TAG, "新R0值与基准值差异在%.0f%%内，予以更新", R0_UPDATE_THRESHOLD * 100);
        //     R0 = new_r0;
        //     save_r0_to_nvs(R0);
        // }
        // else
        // {
        //     ESP_LOGW(TAG, "新R0值与基准值差异过大，拒绝更新");
        //     // R0保持不变
        // }
    }
    else
    {
        ESP_LOGE(TAG, "R0标定失败，没有有效的采样点");
    }
}

void gm502b_control_task(void *pvParameters)
{
    gm_control_msg_t received_msg;
    while (1)
    {
        if (xQueueReceive(sensor_control_queue, &received_msg, portMAX_DELAY) == pdTRUE)
        {
            ESP_LOGI(TAG, "收到传感器控制指令: %d", received_msg.cmd_type);
            switch (received_msg.cmd_type)
            {
            case SENSOR_CMD_POWER_ON:
                if (current_sensor_state == SENSOR_STATE_OFF || SENSOR_STATE_READY)
                {
                    ESP_LOGI(TAG, "用户测试流程：开启传感器电源，开始预热...");
                    s_blow_count = 0;
                    gm_502b_power_on();
                    xTimerStart(sensor_warmup_timer, 0);
                    current_sensor_state = SENSOR_STATE_WARMING_UP;
                }
                break;
            case SENSOR_CMD_POWER_OFF:
                ESP_LOGI(TAG, "关闭传感器电源");
                xTimerStop(sensor_warmup_timer, 0);
                if (data_upload_task_handle != NULL)
                {
                    s_upload_task_should_stop = true; // 请求任务退出
                    vTaskDelay(pdMS_TO_TICKS(250));   // 等待任务退出
                }
                gm_502b_power_off();
                current_sensor_state = SENSOR_STATE_OFF;
                break;
            case SENSOR_CMD_START_UPLOAD:
                if (current_sensor_state == SENSOR_STATE_READY && sf6025_airflow_detected)
                {
                    ESP_LOGI(TAG, "检测到气流，开始数据上传");
                    s_peak_alcohol_level_ppm = 0;
                    s_upload_task_should_stop = false; // <-- 关键修复：重置任务停止标志
                    current_sensor_state = SENSOR_STATE_UPLOADING;
                    xTaskCreate(gm502b_data_upload_task, "sensor_upload", 4096, NULL, 5, &data_upload_task_handle);
                }
                break;
            case SENSOR_CMD_STOP_UPLOAD:
                if (data_upload_task_handle != NULL)
                {
                    vTaskDelete(data_upload_task_handle);
                    data_upload_task_handle = NULL;
                    current_sensor_state = SENSOR_STATE_READY;
                    ESP_LOGI(TAG, "数据上传已停止");
                }
                break;
            case SENSOR_CMD_AIRFLOW_DETECTED:
                ESP_LOGI(TAG, "检测到气流");
                if (current_sensor_state == SENSOR_STATE_READY && data_upload_task_handle == NULL)
                {
                    gm_control_msg_t msg = {.cmd_type = SENSOR_CMD_START_UPLOAD};
                    xQueueSend(sensor_control_queue, &msg, 0);
                }
                break;
            case SENSOR_CMD_AIRFLOW_STOPPED:
                ESP_LOGI(TAG, "气流停止，完成一次吹气检测");
                if (current_sensor_state == SENSOR_STATE_UPLOADING)
                {
                    s_upload_task_should_stop = true;
                    vTaskDelay(pdMS_TO_TICKS(250));
                    int final_alcohol_ppm = s_peak_alcohol_level_ppm;
                    ESP_LOGI(TAG, "最终酒精浓度峰值: %d ppm", final_alcohol_ppm);

                    alert_event_t drinking_event = {
                        .type = ALERT_EVENT_DRINKING_DETECTED,
                        .payload.drinking_data.alcohol_level = final_alcohol_ppm};
                    xQueueSend(alert_queue, &drinking_event, 0);

                    s_blow_count++;
                    ESP_LOGI(TAG, "当前吹气次数: %d", s_blow_count);

                    if (s_blow_count >= 2)
                    {
                        ESP_LOGI(TAG, "已完成两次吹气，将自动关闭传感器");
                        gm_control_msg_t msg_off = {.cmd_type = SENSOR_CMD_POWER_OFF};
                        xQueueSend(sensor_control_queue, &msg_off, 0);
                    }
                    else
                    {
                        current_sensor_state = SENSOR_STATE_READY;
                        ESP_LOGI(TAG, "返回就绪状态，等待下一次吹气...");
                    }
                }
                break;
            case SENSOR_CMD_WARMUP_COMPLETE:
                ESP_LOGI(TAG, "处理预热完成事件 (来自状态: %d)", current_sensor_state);
                if (current_sensor_state == SENSOR_STATE_WARMING_UP)
                {
                    ESP_LOGI(TAG, "用户测试预热完成，震动提醒并等待吹气");
                    current_sensor_state = SENSOR_STATE_READY;
                    notify_start_heating_vibration();
                }
                else if (current_sensor_state == SENSOR_STATE_CALIBRATING)
                {
                    ESP_LOGI(TAG, "后台校准预热完成，开始执行标定...");
                    gm502b_calibrate_r0();
                    if (gm502b_is_calibrated())
                    {
                        ESP_LOGI(TAG, "后台校准成功，自动关闭传感器 R0:%.1f", R0);
                        gm_control_msg_t msg_off = {.cmd_type = SENSOR_CMD_POWER_OFF};
                        xQueueSend(sensor_control_queue, &msg_off, 0);
                    }
                    else
                    {
                        ESP_LOGW(TAG, "后台校准失败，传感器将保持开启以待下次重试");
                        current_sensor_state = SENSOR_STATE_READY;
                    }
                    // if (gm502b_is_calibrated())
                    // {
                    //     ESP_LOGI(TAG, "后台校准成功，自动关闭传感器 R0:%.1f", R0);
                    //     gm_control_msg_t msg_off = {.cmd_type = SENSOR_CMD_POWER_OFF};
                    //     xQueueSend(sensor_control_queue, &msg_off, 0);
                    // }
                    // else
                    // {
                    //     ESP_LOGW(TAG, "后台校准失败，传感器将保持开启以待下次重试");
                    //     current_sensor_state = SENSOR_STATE_READY;
                    // }
                }
                break;
            case SENSOR_CMD_RECALIBRATE_R0:
                // if (current_sensor_state == SENSOR_STATE_OFF)
                // {
                ESP_LOGI(TAG, "后台校准流程：开启传感器电源，开始预热...");
                gm_502b_power_on();
                current_sensor_state = SENSOR_STATE_CALIBRATING; // 进入“后台校准中”状态
                xTimerStart(sensor_warmup_timer, 0);
                // }
                // else
                // {
                //     ESP_LOGW(TAG, "传感器当前不处于OFF状态，忽略后台校准请求");
                // }
                break;
            case SENSOR_CMD_READ_DATA:
                ESP_LOGI(TAG, "收到读取数据指令(暂未处理)");
                break;
            default:
                ESP_LOGW(TAG, "未知的传感器控制指令: %d", received_msg.cmd_type);
                break;
            }
        }
    }
}

void warmup_timer_callback(TimerHandle_t xTimer)
{
    ESP_LOGI(TAG, "传感器预热完成");
    gm_control_msg_t msg = {.cmd_type = SENSOR_CMD_WARMUP_COMPLETE};
    xQueueSend(sensor_control_queue, &msg, 0);
    // current_sensor_state = SENSOR_STATE_READY;
    // notify_start_heating_vibration();
    // if (sf6025_airflow_detected)
    // {
    //     ESP_LOGI(TAG, "预热完成时检测到气流，准备开始数据上传");
    //     gm_control_msg_t msg = {.cmd_type = SENSOR_CMD_START_UPLOAD};
    //     xQueueSend(sensor_control_queue, &msg, 0);
    // }
    // else
    // {
    //     ESP_LOGI(TAG, "预热完成，等待气流信号");
    // }
}

void gm502b_data_upload_task(void *pvParameters)
{
    ESP_LOGI(TAG, "gm_502b数据上传任务启动");
    memset(sma_buffer, 0, sizeof(sma_buffer));
    sma_sum = 0;
    sma_idx = 0;
    sma_count = 0;

    while (!s_upload_task_should_stop)
    {
        int voltage_mv = gm_502b_read_voltage();
        int filtered_mv = sma_filter_update(voltage_mv);
        float ppm = gm502b_voltage_to_ppm(filtered_mv);

        if (ppm > s_peak_alcohol_level_ppm)
        {
            s_peak_alcohol_level_ppm = (int)ppm;
        }

        ESP_LOGI(TAG, "初始读数: %d mV, 滤波后: %d mV, 浓度: %.2f ppm", voltage_mv, filtered_mv, ppm);

        char json_data[128];
        snprintf(json_data, sizeof(json_data),
                 "{\"device\":\"GM502B\",\"ppm\":%.2f,\"airflow\":%s}",
                 ppm, sf6025_airflow_detected ? "true" : "false");
        unified_mqtt_publish("/sensor/gm502b", json_data);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    ESP_LOGI(TAG, "gm_502b数据上传任务正常退出");
    data_upload_task_handle = NULL; // 清理任务句柄
    vTaskDelete(NULL);              // 任务自我删除
}

esp_err_t send_gm502b_command(sensor_cmd_type_t cmd_type, uint32_t param)
{
    if (sensor_control_queue == NULL)
    {
        ESP_LOGE(TAG, "传感器控制队列未初始化");
        return ESP_FAIL;
    }
    gm_control_msg_t msg = {.cmd_type = cmd_type, .param = param};
    if (xQueueSend(sensor_control_queue, &msg, pdMS_TO_TICKS(100)) == pdTRUE)
    {
        return ESP_OK;
    }
    else
    {
        ESP_LOGE(TAG, "发送传感器控制指令失败");
        return ESP_FAIL;
    }
}

bool sf6025_get_airflow_status(void)
{
    return sf6025_airflow_detected;
}

void gm_502b_power_on(void)
{
    gpio_set_level(GM_502B_PWR_PIN, 0);
    ESP_LOGI(TAG, "GM-502B传感器电源已开启");
}

void gm_502b_power_off(void)
{
    gpio_set_level(GM_502B_PWR_PIN, 1);
    ESP_LOGI(TAG, "GM-502B传感器电源已关闭");
}

int gm_502b_read_voltage(void)
{
    if (adc1_handle == NULL)
    {
        ESP_LOGE(TAG, "ADC未初始化，无法读取");
        return -1;
    }
    int adc_raw;
    int voltage = -1;
    ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, GM_502B_ADC_CHANNEL, &adc_raw));
    if (adc_calibration_ok)
    {
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_handle, adc_raw, &voltage));
    }
    return voltage;
}

float gm502b_voltage_to_ppm(int voltage_mv)
{
    if (R0 <= 0)
    {
        ESP_LOGI(TAG, "启动时R0=%.1f", R0);
        ESP_LOGW(TAG, "R0尚未标定，无法计算PPM");
        return 0.0f;
    }
    if (voltage_mv <= 0 || voltage_mv >= (int)VCC_MV)
    {
        return 0.0f;
    }
    float v_out = (float)voltage_mv;
    float r_s = RL_OHM * (VCC_MV - v_out) / v_out;
    float ratio = r_s / R0;
    if (ratio <= 0)
    {
        return 0.0f;
    }
    float ppm = FIT_K * powf(ratio, FIT_A);
    if (ppm > MAX_PPM_OUTPUT)
    {
        return MAX_PPM_OUTPUT;
    }
    return ppm;
}

static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    adc_cali_handle_t handle = NULL;
    esp_err_t ret = ESP_FAIL;
    bool calibrated = false;

    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = unit,
        .chan = channel,
        .atten = atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
    if (ret == ESP_OK)
    {
        calibrated = true;
    }

    *out_handle = handle;
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "校准成功 (Curve Fitting)");
    }
    else if (ret == ESP_ERR_NOT_SUPPORTED)
    {
        ESP_LOGW(TAG, "eFuse中未烧录校准值，跳过软件校准");
    }
    else
    {
        ESP_LOGE(TAG, "校准失败: %s", esp_err_to_name(ret));
    }
    return calibrated;
}

static void example_adc_calibration_deinit(adc_cali_handle_t handle)
{
    ESP_LOGI(TAG, "注销 Curve Fitting 校准方案");
    ESP_ERROR_CHECK(adc_cali_delete_scheme_curve_fitting(handle));
}

bool gm502b_is_calibrated(void)
{
    return (R0 > 0);
}