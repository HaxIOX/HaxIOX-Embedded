/**
 * ICM42688 运动状态识别完整测试程序
 *
 * 功能：
 * 1. 读取加速度计和陀螺仪数据
 * 2. 识别运动状态：静止、走路、跑步、驾车
 * 3. 详细的调试输出
 *
 * 硬件连接：
 * - SDA: GPIO 14
 * - SCL: GPIO 13
 * - VCC: 3.3V
 * - GND: GND
 * - AD0: GND (I2C地址 0x68)
 */

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_main.h"
#include "esp_gatt_common_api.h"

#include "nvs_flash.h"
// ============================================================
// 配置参数
// ============================================================
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_SDA_IO 14
#define I2C_MASTER_SCL_IO 13
#define I2C_MASTER_FREQ_HZ 400000

#define ICM42688_ADDR 0x68
#define WHO_AM_I_REG 0x75
#define WHO_AM_I_VAL 0x47

// 寄存器定义
#define REG_PWR_MGMT0 0x4E
#define REG_GYRO_CONFIG0 0x4F
#define REG_ACCEL_CONFIG0 0x50
#define REG_TEMP_DATA1 0x1D
#define REG_ACCEL_DATA_X1 0x1F

// 运动识别参数
#define SAMPLE_RATE_HZ 10 // 采样率 10Hz
#define WINDOW_SIZE 10    // 1秒窗口
#define SMOOTH_WINDOW 3   // 3秒平滑

static const char *TAG = "ICM42688";

/* ========== BLE配置 ========== */
#define GATTS_SERVICE_UUID 0x00FF
#define GATTS_CHAR_UUID 0xFF01
#define GATTS_NUM_HANDLE 8
#define DEVICE_NAME "GM502B_Sensor"
#define PROFILE_APP_IDX 0

// 全局变量
static uint8_t adv_config_done = 0;
static bool ble_connected = false;
static uint16_t char_handle = 0;
static uint16_t service_handle = 0;
static uint16_t conn_id = 0xFFFF;
static esp_gatt_if_t gatts_if_global = ESP_GATT_IF_NONE;

/* ========== BLE广播配置 ========== */
static esp_ble_adv_data_t adv_data = {
    .set_scan_rsp = false,
    .include_name = true,
    .include_txpower = true,
    .min_interval = 0x0006,
    .max_interval = 0x0010,
    .appearance = 0x00,
    .manufacturer_len = 0,
    .p_manufacturer_data = NULL,
    .service_data_len = 0,
    .p_service_data = NULL,
    .service_uuid_len = 0,
    .p_service_uuid = NULL,
    .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

static esp_ble_adv_data_t scan_rsp_data = {
    .set_scan_rsp = true,
    .include_name = true,
    .include_txpower = false,
    .appearance = 0x00,
    .manufacturer_len = 0,
    .p_manufacturer_data = NULL,
    .service_data_len = 0,
    .p_service_data = NULL,
    .service_uuid_len = 0,
    .p_service_uuid = NULL,
    .flag = 0,
};

static esp_ble_adv_params_t adv_params = {
    .adv_int_min = 0x20,
    .adv_int_max = 0x40,
    .adv_type = ADV_TYPE_IND,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .channel_map = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

/* ========== 函数声明 ========== */
static void send_ble_notification(const char *data);
// ============================================================
// 数据结构
// ============================================================
typedef struct
{
    float ax, ay, az; // 加速度 (g)
    float gx, gy, gz; // 陀螺仪 (dps)
    float temp;       // 温度 (℃)
} imu_data_t;

typedef enum
{
    STATE_STATIC = 0,
    STATE_WALK,
    STATE_RUN,
    STATE_DRIVE
} motion_state_t;

const char *state_names[] = {"静止", "走路", "跑步", "驾车"};

// ============================================================
// 全局变量
// ============================================================
static imu_data_t sample_buffer[WINDOW_SIZE];
static int buf_idx = 0;
static motion_state_t state_history[SMOOTH_WINDOW] = {0};
static int state_hist_idx = 0;
static motion_state_t last_state = STATE_STATIC;

// ============================================================
// I2C 基础函数
// ============================================================

esp_err_t i2c_master_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
        .clk_flags = 0,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK)
        return err;

    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

esp_err_t i2c_write_reg(uint8_t reg, uint8_t data)
{
    uint8_t write_buf[2] = {reg, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, ICM42688_ADDR,
                                      write_buf, 2, pdMS_TO_TICKS(1000));
}

esp_err_t i2c_read_reg(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, ICM42688_ADDR,
                                        &reg, 1, data, len, pdMS_TO_TICKS(1000));
}

// ============================================================
// ICM42688 传感器函数
// ============================================================

esp_err_t icm42688_check_connection(void)
{
    uint8_t who_am_i;
    esp_err_t ret = i2c_read_reg(WHO_AM_I_REG, &who_am_i, 1);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "I2C 读取失败: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "WHO_AM_I = 0x%02X (期望 0x47 或 0x4B)", who_am_i);

    if (who_am_i != 0x47 && who_am_i != 0x4B)
    {
        ESP_LOGE(TAG, "设备 ID 不匹配！");
        ESP_LOGE(TAG, "请检查：");
        ESP_LOGE(TAG, "  1. I2C 连接是否正确");
        ESP_LOGE(TAG, "  2. 传感器地址是否为 0x68 (AD0=GND)");
        ESP_LOGE(TAG, "  3. 电源供电是否正常");
        return ESP_ERR_NOT_FOUND;
    }

    return ESP_OK;
}

esp_err_t icm42688_reset(void)
{
    ESP_LOGI(TAG, "软件复位传感器...");

    // 关闭所有传感器
    esp_err_t ret = i2c_write_reg(REG_PWR_MGMT0, 0x00);
    if (ret != ESP_OK)
        return ret;

    vTaskDelay(pdMS_TO_TICKS(100));

    // 验证复位成功
    uint8_t pwr_val;
    ret = i2c_read_reg(REG_PWR_MGMT0, &pwr_val, 1);
    ESP_LOGI(TAG, "复位后 PWR_MGMT0 = 0x%02X", pwr_val);

    return ret;
}

esp_err_t icm42688_power_on(void)
{
    ESP_LOGI(TAG, "启用加速度计和陀螺仪...");

    // PWR_MGMT0: 0x0F = 0b00001111
    // [3:2] = 11: 陀螺仪低噪声模式
    // [1:0] = 11: 加速度计低噪声模式
    esp_err_t ret = i2c_write_reg(REG_PWR_MGMT0, 0x0F);
    if (ret != ESP_OK)
        return ret;

    vTaskDelay(pdMS_TO_TICKS(50));

    // 验证
    uint8_t pwr_val;
    ret = i2c_read_reg(REG_PWR_MGMT0, &pwr_val, 1);
    ESP_LOGI(TAG, "电源管理 PWR_MGMT0 = 0x%02X %s",
             pwr_val, (pwr_val == 0x0F) ? "✓" : "✗");

    if (pwr_val != 0x0F)
    {
        ESP_LOGW(TAG, "电源配置未生效，但继续执行...");
    }

    return ESP_OK;
}

esp_err_t icm42688_configure(void)
{
    ESP_LOGI(TAG, "配置传感器参数...");

    // 配置陀螺仪：±2000dps, 1kHz ODR
    // GYRO_CONFIG0: [7:5]=FS_SEL, [3:0]=ODR
    // FS_SEL=000 (±2000dps), ODR=0110 (1kHz)
    esp_err_t ret = i2c_write_reg(REG_GYRO_CONFIG0, 0x06);
    if (ret != ESP_OK)
        return ret;

    uint8_t gyro_cfg;
    i2c_read_reg(REG_GYRO_CONFIG0, &gyro_cfg, 1);
    ESP_LOGI(TAG, "陀螺仪配置 = 0x%02X (±2000dps, 1kHz)", gyro_cfg);

    // 配置加速度计：±16g, 1kHz ODR
    // ACCEL_CONFIG0: [7:5]=FS_SEL, [3:0]=ODR
    // FS_SEL=000 (±16g), ODR=0110 (1kHz)
    ret = i2c_write_reg(REG_ACCEL_CONFIG0, 0x06);
    if (ret != ESP_OK)
        return ret;

    uint8_t accel_cfg;
    i2c_read_reg(REG_ACCEL_CONFIG0, &accel_cfg, 1);
    ESP_LOGI(TAG, "加速度配置 = 0x%02X (±16g, 1kHz)", accel_cfg);

    vTaskDelay(pdMS_TO_TICKS(50));

    return ESP_OK;
}

esp_err_t icm42688_read_raw(imu_data_t *data)
{
    uint8_t raw[14];

    // 从 TEMP_DATA1 连续读取 14 字节
    esp_err_t ret = i2c_read_reg(REG_TEMP_DATA1, raw, 14);
    if (ret != ESP_OK)
        return ret;

    // 解析温度
    int16_t temp_raw = (int16_t)((raw[0] << 8) | raw[1]);
    data->temp = (temp_raw / 132.48f) + 25.0f;

    // 解析加速度 (±16g)
    int16_t ax_raw = (int16_t)((raw[2] << 8) | raw[3]);
    int16_t ay_raw = (int16_t)((raw[4] << 8) | raw[5]);
    int16_t az_raw = (int16_t)((raw[6] << 8) | raw[7]);

    float accel_scale = 16.0f / 32768.0f;
    data->ax = ax_raw * accel_scale;
    data->ay = ay_raw * accel_scale;
    data->az = az_raw * accel_scale;

    // 解析陀螺仪 (±2000dps)
    int16_t gx_raw = (int16_t)((raw[8] << 8) | raw[9]);
    int16_t gy_raw = (int16_t)((raw[10] << 8) | raw[11]);
    int16_t gz_raw = (int16_t)((raw[12] << 8) | raw[13]);

    float gyro_scale = 2000.0f / 32768.0f;
    data->gx = gx_raw * gyro_scale;
    data->gy = gy_raw * gyro_scale;
    data->gz = gz_raw * gyro_scale;

    return ESP_OK;
}

esp_err_t icm42688_verify_data_update(void)
{
    ESP_LOGI(TAG, "验证数据是否更新...");

    imu_data_t data1, data2, data3;

    if (icm42688_read_raw(&data1) != ESP_OK)
        return ESP_FAIL;
    ESP_LOGI(TAG, "读取 1: aX=%.3f aY=%.3f aZ=%.3f", data1.ax, data1.ay, data1.az);
    vTaskDelay(pdMS_TO_TICKS(100));

    if (icm42688_read_raw(&data2) != ESP_OK)
        return ESP_FAIL;
    ESP_LOGI(TAG, "读取 2: aX=%.3f aY=%.3f aZ=%.3f", data2.ax, data2.ay, data2.az);
    vTaskDelay(pdMS_TO_TICKS(100));

    if (icm42688_read_raw(&data3) != ESP_OK)
        return ESP_FAIL;
    ESP_LOGI(TAG, "读取 3: aX=%.3f aY=%.3f aZ=%.3f", data3.ax, data3.ay, data3.az);

    // 检查数据是否变化
    bool changed_1_2 = (data1.ax != data2.ax || data1.ay != data2.ay || data1.az != data2.az);
    bool changed_2_3 = (data2.ax != data3.ax || data2.ay != data3.ay || data2.az != data3.az);

    if (!changed_1_2 && !changed_2_3)
    {
        ESP_LOGE(TAG, "✗ 数据未变化！传感器可能未正确工作");
        ESP_LOGE(TAG, "可能原因：");
        ESP_LOGE(TAG, "  1. 传感器未正确初始化");
        ESP_LOGE(TAG, "  2. 电源管理配置失败");
        ESP_LOGE(TAG, "  3. I2C 通信错误但未检测到");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "✓ 数据正常更新");
    return ESP_OK;
}

esp_err_t icm42688_init(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "开始初始化 ICM42688");
    ESP_LOGI(TAG, "========================================");

    // 1. 初始化 I2C
    ESP_LOGI(TAG, "步骤 1/6: 初始化 I2C 总线");
    esp_err_t ret = i2c_master_init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "I2C 初始化失败: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "✓ I2C 初始化成功");
    vTaskDelay(pdMS_TO_TICKS(100));

    // 2. 检查连接
    ESP_LOGI(TAG, "步骤 2/6: 检查传感器连接");
    ret = icm42688_check_connection();
    if (ret != ESP_OK)
        return ret;
    ESP_LOGI(TAG, "✓ 传感器连接正常");

    // 3. 软件复位
    ESP_LOGI(TAG, "步骤 3/6: 软件复位");
    ret = icm42688_reset();
    if (ret != ESP_OK)
        return ret;
    ESP_LOGI(TAG, "✓ 复位完成");

    // 4. 启动传感器
    ESP_LOGI(TAG, "步骤 4/6: 启动传感器");
    ret = icm42688_power_on();
    if (ret != ESP_OK)
        return ret;
    ESP_LOGI(TAG, "✓ 传感器已启动");

    // 5. 配置参数
    ESP_LOGI(TAG, "步骤 5/6: 配置参数");
    ret = icm42688_configure();
    if (ret != ESP_OK)
        return ret;
    ESP_LOGI(TAG, "✓ 参数配置完成");

    // 6. 验证数据
    ESP_LOGI(TAG, "步骤 6/6: 验证数据更新");
    ret = icm42688_verify_data_update();
    if (ret != ESP_OK)
        return ret;

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "✓ ICM42688 初始化成功！");
    ESP_LOGI(TAG, "========================================");

    return ESP_OK;
}

// 改进后的峰值检测函数示例
int find_peaks(const float *data, int size, float threshold)
{
    int peaks = 0;
    int last_peak_idx = -1;
    float min_peak_interval = 0.3; // 0.3秒

    for (int i = 1; i < size - 1; i++)
    {
        if (data[i] > threshold &&
            data[i] > data[i - 1] &&
            data[i] >= data[i + 1])
        {

            // 检查与上一个峰值的时间间隔
            float current_time = (float)i / SAMPLE_RATE_HZ;
            float last_peak_time = (last_peak_idx != -1) ? (float)last_peak_idx / SAMPLE_RATE_HZ : -1;

            if (last_peak_idx == -1 || (current_time - last_peak_time) > min_peak_interval)
            {
                peaks++;
                last_peak_idx = i;
            }
        }
    }
    return peaks;
}

// ============================================================
// 运动识别函数
// ============================================================

void calculate_features(float *accel_std, float *gyro_mean, int *peaks, float *step_freq)
{
    // 计算加速度幅值
    float accel_mag[WINDOW_SIZE];
    float gyro_mag[WINDOW_SIZE];
    float sum_a = 0, sum_g = 0;

    for (int i = 0; i < WINDOW_SIZE; i++)
    {
        accel_mag[i] = sqrtf(sample_buffer[i].ax * sample_buffer[i].ax +
                             sample_buffer[i].ay * sample_buffer[i].ay +
                             sample_buffer[i].az * sample_buffer[i].az);
        gyro_mag[i] = sqrtf(sample_buffer[i].gx * sample_buffer[i].gx +
                            sample_buffer[i].gy * sample_buffer[i].gy +
                            sample_buffer[i].gz * sample_buffer[i].gz);
        sum_a += accel_mag[i];
        sum_g += gyro_mag[i];
    }

    float mean_a = sum_a / WINDOW_SIZE;
    *gyro_mean = sum_g / WINDOW_SIZE;

    // 计算加速度标准差
    float var = 0;
    for (int i = 0; i < WINDOW_SIZE; i++)
    {
        float diff = accel_mag[i] - mean_a;
        var += diff * diff;
    }
    *accel_std = sqrtf(var / WINDOW_SIZE);

    // 峰值检测
    // 阈值 = 加速度均值 + k * 加速度标准差
    // k是一个需要通过实验确定的系数，通常在 1.5到 2.0 之间
    float threshold = mean_a + 1.5f * (*accel_std);
    int peak_count = find_peaks(accel_mag, WINDOW_SIZE, threshold);
    *peaks = peak_count;
    *step_freq = (float)peak_count / 1; // 1秒内的峰值数量
}

// 2

motion_state_t classify_motion(float accel_std, float gyro_mean, float step_freq) {
    // 优先级 1: 静止 (所有特征都非常小)
    if (accel_std < 0.05f && gyro_mean < 3.0f) {
        return STATE_STATIC;
    }

    // 优先级 2: 跑步 (高步频，高标准差)
    if (step_freq > 2.5f && accel_std >= 0.4f) {
        return STATE_RUN;
    }

    // 优先级 3: 走路 (中等步频，中等标准差)
    if (step_freq >= 0.8f && step_freq <= 2.5f && accel_std >= 0.08f) {
        return STATE_WALK;
    }

    // 优先级 4: 驾车 (无步频，有中等陀螺仪和标准差)
    // 确保它不会被误判为走路
    if (step_freq < 0.8f && gyro_mean >= 3.0f && accel_std >= 0.05f) {
        return STATE_DRIVE;
    }

    // 默认状态（无法归类时）
    return STATE_STATIC;
}

motion_state_t smooth_state(motion_state_t new_state)
{
    state_history[state_hist_idx] = new_state;
    state_hist_idx = (state_hist_idx + 1) % SMOOTH_WINDOW;

    int votes[4] = {0};
    for (int i = 0; i < SMOOTH_WINDOW; i++)
    {
        votes[state_history[i]]++;
    }

    motion_state_t winner = STATE_STATIC;
    int max_votes = votes[0];
    for (int i = 1; i < 4; i++)
    {
        if (votes[i] > max_votes)
        {
            max_votes = votes[i];
            winner = (motion_state_t)i;
        }
    }

    return winner;
}

// ============================================================
// 主任务
// ============================================================

void imu_task(void *pvParameters)
{
    ESP_LOGI(TAG, "IMU 任务启动");
    ESP_LOGI(TAG, "采样率: %d Hz, 窗口: %d 秒", SAMPLE_RATE_HZ, WINDOW_SIZE / SAMPLE_RATE_HZ);

    int sample_count = 0;
    char msg[128*4];
    while (1)
    {
        imu_data_t data;

        // 读取数据
        if (icm42688_read_raw(&data) == ESP_OK)
        {
            sample_count++;

            // 前 3 次打印详细数据
            if (sample_count <= 3)
            {
                ESP_LOGI(TAG, "[样本 %d] aX=%.3f aY=%.3f aZ=%.3f | gX=%.1f gY=%.1f gZ=%.1f | T=%.1f℃",
                         sample_count, data.ax, data.ay, data.az,
                         data.gx, data.gy, data.gz, data.temp);
            }

            // 存入缓冲区
            sample_buffer[buf_idx++] = data;

            // 缓冲区满，进行分类
            if (buf_idx >= WINDOW_SIZE)
            {
                float accel_std, gyro_mean, step_freq;
                int peaks;

                calculate_features(&accel_std, &gyro_mean, &peaks, &step_freq);

                motion_state_t raw_state = classify_motion(accel_std, gyro_mean, step_freq);
                motion_state_t final_state = smooth_state(raw_state);

                ESP_LOGI(TAG, "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
                ESP_LOGI(TAG, "特征: a_std=%.3fg  g_avg=%.1fdps  峰值=%d  步频=%.2fHz",

                         accel_std, gyro_mean, peaks, step_freq);
                snprintf(msg, sizeof(msg),
                         "特征: a_std=%.3fg  g_avg=%.1fdps  峰值=%d  步频=%.2fHz\n",
                         accel_std, gyro_mean, peaks, step_freq);
                send_ble_notification(msg);
                if (final_state != last_state)
                {
                    ESP_LOGW(TAG, ">>> 状态变化: %s → %s <<<",
                             state_names[last_state], state_names[final_state]);
                    last_state = final_state;
                }

                ESP_LOGI(TAG, "当前状态: %s (原始: %s)",
                         state_names[final_state], state_names[raw_state]);
                snprintf(msg, sizeof(msg),
                         "当前状态: %s (原始: %s)\n",
                         state_names[final_state], state_names[raw_state]);
                send_ble_notification(msg);
                buf_idx = 0;
            }
        }
        else
        {
            ESP_LOGE(TAG, "读取失败！");
        }

        vTaskDelay(pdMS_TO_TICKS(1000 / SAMPLE_RATE_HZ));
    }
}

/* ========== BLE事件处理 ========== */
static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    switch (event)
    {
    case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "广播数据设置完成");
        adv_config_done &= (~0x01);
        if (adv_config_done == 0)
        {
            esp_ble_gap_start_advertising(&adv_params);
        }
        break;

    case ESP_GAP_BLE_SCAN_RSP_DATA_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "扫描响应数据设置完成");
        adv_config_done &= (~0x02);
        if (adv_config_done == 0)
        {
            esp_ble_gap_start_advertising(&adv_params);
        }
        break;

    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
        if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS)
        {
            ESP_LOGI(TAG, "✓ BLE广播启动成功");
        }
        else
        {
            ESP_LOGE(TAG, "✗ 广播启动失败: %d", param->adv_start_cmpl.status);
        }
        break;

    case ESP_GAP_BLE_UPDATE_CONN_PARAMS_EVT:
        ESP_LOGI(TAG, "连接参数更新: status=%d, interval=%d-%d, latency=%d, timeout=%d",
                 param->update_conn_params.status,
                 param->update_conn_params.min_int,
                 param->update_conn_params.max_int,
                 param->update_conn_params.latency,
                 param->update_conn_params.timeout);
        break;

    default:
        break;
    }
}

static void gatts_event_handler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if, esp_ble_gatts_cb_param_t *param)
{
    switch (event)
    {
    case ESP_GATTS_REG_EVT:
        ESP_LOGI(TAG, "GATT服务注册, status=%d, app_id=%d", param->reg.status, param->reg.app_id);

        gatts_if_global = gatts_if;
        esp_ble_gap_set_device_name(DEVICE_NAME);

        // 配置广播数据
        esp_ble_gap_config_adv_data(&adv_data);
        adv_config_done |= 0x01;

        esp_ble_gap_config_adv_data(&scan_rsp_data);
        adv_config_done |= 0x02;

        // 创建GATT服务
        esp_gatt_srvc_id_t service_id = {
            .is_primary = true,
            .id.inst_id = 0x00,
            .id.uuid.len = ESP_UUID_LEN_16,
            .id.uuid.uuid.uuid16 = GATTS_SERVICE_UUID,
        };
        esp_ble_gatts_create_service(gatts_if, &service_id, GATTS_NUM_HANDLE);
        break;

    case ESP_GATTS_CREATE_EVT:
        ESP_LOGI(TAG, "服务创建完成, status=%d, handle=%d",
                 param->create.status, param->create.service_handle);

        service_handle = param->create.service_handle;

        // 启动服务
        esp_ble_gatts_start_service(service_handle);

        // 添加特征
        esp_bt_uuid_t char_uuid = {
            .len = ESP_UUID_LEN_16,
            .uuid.uuid16 = GATTS_CHAR_UUID,
        };

        esp_ble_gatts_add_char(service_handle, &char_uuid,
                               ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
                               ESP_GATT_CHAR_PROP_BIT_READ |
                                   ESP_GATT_CHAR_PROP_BIT_WRITE |
                                   ESP_GATT_CHAR_PROP_BIT_NOTIFY,
                               NULL, NULL);
        break;

    case ESP_GATTS_ADD_CHAR_EVT:
        ESP_LOGI(TAG, "特征添加完成, status=%d, handle=%d",
                 param->add_char.status, param->add_char.attr_handle);

        char_handle = param->add_char.attr_handle;

        // 添加CCCD描述符
        esp_bt_uuid_t cccd_uuid = {
            .len = ESP_UUID_LEN_16,
            .uuid.uuid16 = ESP_GATT_UUID_CHAR_CLIENT_CONFIG,
        };

        esp_ble_gatts_add_char_descr(service_handle, &cccd_uuid,
                                     ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
                                     NULL, NULL);
        break;

    case ESP_GATTS_ADD_CHAR_DESCR_EVT:
        ESP_LOGI(TAG, "CCCD描述符添加完成, status=%d", param->add_char_descr.status);
        ESP_LOGI(TAG, "✓ GATT服务初始化完成，准备接受连接");
        break;

    case ESP_GATTS_CONNECT_EVT:
        ESP_LOGI(TAG, "✓ 客户端已连接, conn_id=%d", param->connect.conn_id);

        conn_id = param->connect.conn_id;
        ble_connected = true;

        // 更新连接参数
        esp_ble_conn_update_params_t conn_params = {0};
        memcpy(conn_params.bda, param->connect.remote_bda, sizeof(esp_bd_addr_t));
        conn_params.min_int = 0x10; // 20ms
        conn_params.max_int = 0x20; // 40ms
        conn_params.latency = 0;
        conn_params.timeout = 400; // 4s
        esp_ble_gap_update_conn_params(&conn_params);
        break;

    case ESP_GATTS_DISCONNECT_EVT:
        ESP_LOGI(TAG, "客户端断开连接, reason=%d", param->disconnect.reason);
        ble_connected = false;
        conn_id = 0xFFFF;

        // 重新启动广播
        esp_ble_gap_start_advertising(&adv_params);
        break;

    case ESP_GATTS_WRITE_EVT:
        ESP_LOGI(TAG, "收到写入请求, handle=%d, len=%d",
                 param->write.handle, param->write.len);

        // if (param->write.len > 0)
        // {
        //     char cmd = param->write.value[0];
        //     if (cmd == '1')
        //     {
        //         if (gm502b_power_control(true) == ESP_OK)
        //         {
        //             ESP_LOGI(TAG, "传感器已开启");
        //             send_ble_notification("Sensor ON");
        //         }
        //     }
        //     else if (cmd == '0')
        //     {
        //         if (gm502b_power_control(false) == ESP_OK)
        //         {
        //             ESP_LOGI(TAG, "传感器已关闭");
        //             send_ble_notification("Sensor OFF");
        //         }
        //     }
        // }

        // 发送响应
        if (param->write.need_rsp)
        {
            esp_ble_gatts_send_response(gatts_if, param->write.conn_id,
                                        param->write.trans_id,
                                        ESP_GATT_OK, NULL);
        }
        break;

    case ESP_GATTS_MTU_EVT:
        ESP_LOGI(TAG, "MTU交换完成, MTU=%d", param->mtu.mtu);
        break;

    default:
        break;
    }
}

/* ========== 发送BLE通知 ========== */
static void send_ble_notification(const char *data)
{
    if (ble_connected && char_handle != 0 && gatts_if_global != ESP_GATT_IF_NONE)
    {
        esp_err_t ret = esp_ble_gatts_send_indicate(
            gatts_if_global,
            conn_id,
            char_handle,
            strlen(data),
            (uint8_t *)data,
            false);

        if (ret != ESP_OK)
        {
            ESP_LOGW(TAG, "发送通知失败: %s", esp_err_to_name(ret));
        }
    }
}

/* ========== BLE初始化 ========== */
static void ble_init(void)
{
    ESP_LOGI(TAG, "开始初始化BLE...");

    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));

    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_ERROR_CHECK(esp_ble_gatts_register_callback(gatts_event_handler));
    ESP_ERROR_CHECK(esp_ble_gap_register_callback(gap_event_handler));
    ESP_ERROR_CHECK(esp_ble_gatts_app_register(PROFILE_APP_IDX));

    // 设置合理的MTU
    ESP_ERROR_CHECK(esp_ble_gatt_set_local_mtu(200));

    ESP_LOGI(TAG, "✓ BLE初始化完成");
}

// ============================================================
// 主函数
// ============================================================

void app_main(void)
{
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "╔═══════════════════════════════════════════╗");
    ESP_LOGI(TAG, "║   ICM42688 运动状态识别测试程序          ║");
    ESP_LOGI(TAG, "║   版本: 2.0                              ║");
    ESP_LOGI(TAG, "╚═══════════════════════════════════════════╝");
    ESP_LOGI(TAG, "");
    // NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    // 初始化传感器
    esp_err_t ret1 = icm42688_init();
    if (ret1 != ESP_OK)
    {
        ESP_LOGE(TAG, "初始化失败，程序终止");
        return;
    }

    // 等待一下
    vTaskDelay(pdMS_TO_TICKS(500));

    // 启动任务
    xTaskCreate(imu_task, "imu_task", 8192, NULL, 5, NULL);
    ble_init();
    ESP_LOGI(TAG, "开始运动识别...\n");
}