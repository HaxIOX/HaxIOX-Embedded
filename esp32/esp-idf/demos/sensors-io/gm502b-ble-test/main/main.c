/*
 * GM502B BLE传感器 - 修复连接问题版本
 * 
 * 硬件连接:
 *    - I2C: SDA=GPIO15, SCL=GPIO16
 *    - PCA9555地址: 0x20
 *    - GM-502B ADC: GPIO3 (ADC1_CH2)
 *    - SF6025气流: GPIO1
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "driver/gpio.h"
#include "nvs_flash.h"
#include <math.h>

// BLE
#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_main.h"
#include "esp_gatt_common_api.h"

// I2C
#include "driver/i2c.h"

static const char *TAG = "GM502B_BLE";

/* ========== 硬件配置 ========== */
#define I2C_MASTER_SCL_IO   GPIO_NUM_16
#define I2C_MASTER_SDA_IO   GPIO_NUM_15
#define I2C_MASTER_NUM      I2C_NUM_0
#define I2C_MASTER_FREQ_HZ  100000
#define PCA9555_ADDR        0x20

#define PCA9555_CONFIG_PORT0    0x06
#define PCA9555_OUTPUT_PORT0    0x02
#define GM_502B_PWR_IO_PORT     0
#define GM_502B_PWR_IO_PIN      2

#define GM_502B_ADC_CHANNEL ADC_CHANNEL_1
#define SF6025_PIN          GPIO_NUM_1
#define EXAMPLE_ADC_ATTEN   ADC_ATTEN_DB_12

#define R0_CALIBRATION_SAMPLES 30   // 采样总数
#define R0_CALIBRATION_DISCARD 10   // 丢弃前10个样本

/* ========== 传感器参数 ========== */
static const float VCC_MV = 3300.0f;
static const float RL_OHM = 20000.0f;
static float R0 = -1.0f;//50000.0f;
static const float FIT_K = 1.1174f;
static const float FIT_A = -2.1869f;
#define MAX_PPM_OUTPUT 500.0f

/* ========== BLE配置 ========== */
#define GATTS_SERVICE_UUID   0x00FF
#define GATTS_CHAR_UUID      0xFF01
#define GATTS_NUM_HANDLE     8
#define DEVICE_NAME          "GM502B_Sensor"
#define PROFILE_APP_IDX      0

// 全局变量
static uint8_t adv_config_done = 0;
static bool ble_connected = false;
static uint16_t char_handle = 0;
static uint16_t service_handle = 0;
static uint16_t conn_id = 0xFFFF;
static esp_gatt_if_t gatts_if_global = ESP_GATT_IF_NONE;

static adc_oneshot_unit_handle_t adc1_handle = NULL;
static adc_cali_handle_t adc1_cali_handle = NULL;
static bool adc_calibration_ok = false;
static volatile bool sf6025_airflow_detected = false;
static volatile bool sensor_powered = false;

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
static esp_err_t pca9555_write_register(uint8_t reg_addr, uint8_t data);
static esp_err_t pca9555_read_register(uint8_t reg_addr, uint8_t *data);
static esp_err_t gm502b_power_control(bool power_on);
void calibrate_r0(void);
/* ========== BLE事件处理 ========== */
static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    switch (event) {
    case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "广播数据设置完成");
        adv_config_done &= (~0x01);
        if (adv_config_done == 0) {
            esp_ble_gap_start_advertising(&adv_params);
        }
        break;
        
    case ESP_GAP_BLE_SCAN_RSP_DATA_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "扫描响应数据设置完成");
        adv_config_done &= (~0x02);
        if (adv_config_done == 0) {
            esp_ble_gap_start_advertising(&adv_params);
        }
        break;
        
    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
        if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            ESP_LOGI(TAG, "✓ BLE广播启动成功");
        } else {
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
    switch (event) {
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
        conn_params.min_int = 0x10;    // 20ms
        conn_params.max_int = 0x20;    // 40ms
        conn_params.latency = 0;
        conn_params.timeout = 400;     // 4s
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
        
        if (param->write.len > 0) {
            char cmd = param->write.value[0];
            if (cmd == '1') {
                if (gm502b_power_control(true) == ESP_OK) {
                    ESP_LOGI(TAG, "传感器已开启");
                    send_ble_notification("Sensor ON");
                }
            } else if (cmd == '0') {
                if (gm502b_power_control(false) == ESP_OK) {
                    ESP_LOGI(TAG, "传感器已关闭");
                    send_ble_notification("Sensor OFF");
                }
            }
        }
        
        // 发送响应
        if (param->write.need_rsp) {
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
    if (ble_connected && char_handle != 0 && gatts_if_global != ESP_GATT_IF_NONE) {
        esp_err_t ret = esp_ble_gatts_send_indicate(
            gatts_if_global,
            conn_id,
            char_handle,
            strlen(data),
            (uint8_t *)data,
            false);
        
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "发送通知失败: %s", esp_err_to_name(ret));
        }
    }
}

/* ========== I2C初始化 ========== */
static esp_err_t i2c_master_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    
    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0));
    
    ESP_LOGI(TAG, "I2C初始化成功 (SDA:GPIO%d, SCL:GPIO%d)",
             I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
    return ESP_OK;
}

/* ========== PCA9555操作 ========== */
static esp_err_t pca9555_write_register(uint8_t reg_addr, uint8_t data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (PCA9555_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t pca9555_read_register(uint8_t reg_addr, uint8_t *data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (PCA9555_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (PCA9555_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read_byte(cmd, data, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t gm502b_power_control(bool power_on)
{
    uint8_t output_val;
    esp_err_t ret = pca9555_read_register(PCA9555_OUTPUT_PORT0, &output_val);
    if (ret != ESP_OK) return ret;
    
    if (power_on) {
        output_val &= ~(1 << GM_502B_PWR_IO_PIN);
    } else {
        output_val |= (1 << GM_502B_PWR_IO_PIN);
    }
    
    ret = pca9555_write_register(PCA9555_OUTPUT_PORT0, output_val);
    if (ret == ESP_OK) {
        sensor_powered = power_on;
        ESP_LOGI(TAG, "GM-502B电源%s", power_on ? "开启" : "关闭");
    }
    return ret;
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

/* ========== 气流传感器中断 ========== */
static void IRAM_ATTR sf6025_isr_handler(void *arg)
{
    sf6025_airflow_detected = gpio_get_level(SF6025_PIN);
}

/* ========== 传感器初始化 ========== */
static void sensor_init(void)
{
    ESP_LOGI(TAG, "初始化传感器...");
    
    // I2C和PCA9555
    ESP_ERROR_CHECK(i2c_master_init());
    
    uint8_t config_val;
    pca9555_read_register(PCA9555_CONFIG_PORT0, &config_val);
    config_val &= ~(1 << GM_502B_PWR_IO_PIN);
    pca9555_write_register(PCA9555_CONFIG_PORT0, config_val);
    
    // 气流传感器
    gpio_config_t sf6025_conf = {
        .pin_bit_mask = (1ULL << SF6025_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };
    gpio_config(&sf6025_conf);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(SF6025_PIN, sf6025_isr_handler, NULL);

    // ADC
    adc_oneshot_unit_init_cfg_t init_config = {.unit_id = ADC_UNIT_1};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .atten = EXAMPLE_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, GM_502B_ADC_CHANNEL, &config));

    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = ADC_UNIT_1,
        .chan = GM_502B_ADC_CHANNEL,
        .atten = EXAMPLE_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_curve_fitting(&cali_config, &adc1_cali_handle) == ESP_OK) {
        adc_calibration_ok = true;
    }

    ESP_LOGI(TAG, "✓ 传感器初始化完成");
    
    vTaskDelay(pdMS_TO_TICKS(100));
    gm502b_power_control(true);
}

/* ========== 读取传感器 ========== */
static int read_sensor_voltage(void)
{
    int adc_raw, voltage = 0;
    if (adc_oneshot_read(adc1_handle, GM_502B_ADC_CHANNEL, &adc_raw) == ESP_OK) {
        if (adc_calibration_ok) {
            adc_cali_raw_to_voltage(adc1_cali_handle, adc_raw, &voltage);
        }
    }
    return voltage;
}

static float voltage_to_ppm(int voltage_mv)
{
     if (R0 <= 0) { // 检查 R0 是否已标定
        ESP_LOGW(TAG, "R0尚未标定，无法计算PPM");
        return 0.0f;
    }
    if (voltage_mv <= 0 || voltage_mv >= (int)VCC_MV) return 0.0f;
    
    float v_out = (float)voltage_mv;
    float r_s = RL_OHM * (VCC_MV - v_out) / v_out;
    float ratio = r_s / R0;
    
    if (ratio <= 0) return 0.0f;
    
    float ppm = FIT_K * powf(ratio, FIT_A);
    return (ppm > MAX_PPM_OUTPUT) ? MAX_PPM_OUTPUT : ppm;
}

/* ========== 传感器任务 ========== */
static void sensor_task(void *pvParameters)
{
    bool last_airflow = false;
    char msg[128];
    
    ESP_LOGI(TAG, "传感器任务启动，预热60秒...");
    vTaskDelay(pdMS_TO_TICKS(60000));
    ESP_LOGI(TAG, "预热完成，开始监测");
    calibrate_r0();
    while (1) {
        int voltage = read_sensor_voltage();
            float ppm = voltage_to_ppm(voltage);
            
            ESP_LOGI(TAG, "电压:%dmV, PPM:%.2f", voltage, ppm);
        if (sf6025_airflow_detected != last_airflow) {
            last_airflow = sf6025_airflow_detected;
            
            if (sf6025_airflow_detected) {
                ESP_LOGI(TAG, "检测到气流");
                // snprintf(msg, sizeof(msg), "{\"airflow\":true}\n");
                // send_ble_notification(msg);
                
                // if (!sensor_powered) {
                //     gm502b_power_control(true);
                //     vTaskDelay(pdMS_TO_TICKS(2000));
                // }
            } else {
                ESP_LOGI(TAG, "气流停止");
                // snprintf(msg, sizeof(msg), "{\"airflow\":false}");
                // send_ble_notification(msg);
            }
        }
        
        // if (sensor_powered && sf6025_airflow_detected) {
            // int voltage = read_sensor_voltage();
            // float ppm = voltage_to_ppm(voltage);
            
            // ESP_LOGI(TAG, "电压:%dmV, PPM:%.2f", voltage, ppm);
            
            snprintf(msg, sizeof(msg), 
                    "{\"voltage\":%d,\"ppm\":%.2f}\n",
                    voltage, ppm);
            send_ble_notification(msg);
            
            vTaskDelay(pdMS_TO_TICKS(300));
        // } else {
        //     vTaskDelay(pdMS_TO_TICKS(500));
        // }
    }
}



void calibrate_r0(void) {
    ESP_LOGI(TAG, "开始执行R0自动标定...");
    long long total_voltage_mv = 0;
    int valid_samples = 0;

    // 采集多组数据以计算平均值
    for (int i = 0; i < R0_CALIBRATION_SAMPLES; i++) {
        int voltage_mv = read_sensor_voltage();
        if (voltage_mv > 0) {
            // 丢弃预热后前几组不稳定的数据
            if (i >= R0_CALIBRATION_DISCARD) {
                total_voltage_mv += voltage_mv;
                valid_samples++;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100)); // 每次采样间隔100ms
    }

    if (valid_samples > 0) {
        float avg_voltage_mv = (float)total_voltage_mv / valid_samples;
        float new_r0 = RL_OHM * (VCC_MV - avg_voltage_mv) / avg_voltage_mv;

        // 更新全局R0值
        R0 = new_r0;
        ESP_LOGI(TAG, "R0标定完成。新的R0值为: %.1f Ω", R0);
    } else {
        ESP_LOGE(TAG, "R0标定失败，无法采集到有效数据。");
    }
}

/* ========== 主函数 ========== */
void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  GM502B BLE传感器 v2.0");
    ESP_LOGI(TAG, "========================================");
    
    // NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // 初始化
    sensor_init();
    ble_init();
    
    // 创建任务
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  系统就绪");
    ESP_LOGI(TAG, "  设备名称: %s", DEVICE_NAME);
    ESP_LOGI(TAG, "  等待BLE连接...");
    ESP_LOGI(TAG, "========================================");
}