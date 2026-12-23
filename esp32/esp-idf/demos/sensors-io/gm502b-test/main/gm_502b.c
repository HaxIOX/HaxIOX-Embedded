#include "gm_502b.h"
#include <math.h>
#include "nvs_flash.h"
#include "nvs.h"

static const char *TAG = "GM502B-DEMO";

// 全局变量
static float R0 = -1.0f;  // R0阻值，-1.0f表示未标定
static adc_oneshot_unit_handle_t adc1_handle = NULL;
static adc_cali_handle_t adc1_cali_handle = NULL;
static bool adc_calibration_ok = false;

// 滑动平均滤波器
static int sma_buffer[SMA_WINDOW_SIZE] = {0};
static int sma_sum = 0;
static int sma_idx = 0;
static int sma_count = 0;

// 静态函数声明
static bool adc_calibration_init(adc_unit_t unit, adc_channel_t channel, 
                                 adc_atten_t atten, adc_cali_handle_t *out_handle);
static int sma_filter_update(int new_value);
static esp_err_t save_r0_to_nvs(float r0_value);
static esp_err_t load_r0_from_nvs(void);
static void adc_calibration_deinit(adc_cali_handle_t handle);

/**
 * @brief 初始化GM-502B传感器
 */
void gm_502b_init(void)
{
    ESP_LOGI(TAG, "初始化GM-502B酒精传感器...");
    
    // 初始化NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // 配置电源控制引脚
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << GM_502B_PWR_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
    gm_502b_power_off();
    
    // 初始化ADC
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc1_handle));
    
    adc_oneshot_chan_cfg_t config = {
        .atten = EXAMPLE_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, GM_502B_ADC_CHANNEL, &config));
    
    // ADC校准
    adc_calibration_ok = adc_calibration_init(ADC_UNIT_1, GM_502B_ADC_CHANNEL, 
                                              EXAMPLE_ADC_ATTEN, &adc1_cali_handle);
    
    // 从NVS加载R0
    load_r0_from_nvs();
    
    ESP_LOGI(TAG, "GM-502B初始化完成，R0=%.1f Ω", R0);
}

/**
 * @brief 打开传感器电源
 */
void gm_502b_power_on(void)
{
    gpio_set_level(GM_502B_PWR_PIN, 0);
    ESP_LOGI(TAG, "传感器电源已开启");
}

/**
 * @brief 关闭传感器电源
 */
void gm_502b_power_off(void)
{
    gpio_set_level(GM_502B_PWR_PIN, 1);
    ESP_LOGI(TAG, "传感器电源已关闭");
}

/**
 * @brief 读取ADC电压值（毫伏）
 */
int gm_502b_read_voltage(void)
{
    if (adc1_handle == NULL) {
        ESP_LOGE(TAG, "ADC未初始化");
        return -1;
    }
    
    int adc_raw;
    int voltage = -1;
    
    ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, GM_502B_ADC_CHANNEL, &adc_raw));
    
    if (adc_calibration_ok) {
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_handle, adc_raw, &voltage));
    }
    
    return voltage;
}

/**
 * @brief 电压转换为PPM浓度
 */
float gm_502b_voltage_to_ppm(int voltage_mv)
{
    if (R0 <= 0) {
        ESP_LOGW(TAG, "R0尚未标定，无法计算PPM");
        return 0.0f;
    }
    
    if (voltage_mv <= 0 || voltage_mv >= (int)VCC_MV) {
        return 0.0f;
    }
    
    // 计算传感器电阻Rs
    float v_out = (float)voltage_mv;
    float r_s = RL_OHM * (VCC_MV - v_out) / v_out;
    
    // 计算Rs/R0比值
    float ratio = r_s / R0;
    if (ratio <= 0) {
        return 0.0f;
    }
    
    // 根据拟合曲线计算PPM
    float ppm = FIT_K * powf(ratio, FIT_A);
    
    if (ppm > MAX_PPM_OUTPUT) {
        return MAX_PPM_OUTPUT;
    }
    
    return ppm;
}

/**
 * @brief R0校准
 */
void gm_502b_calibrate_r0(void)
{
    ESP_LOGI(TAG, "开始R0自动标定...");
    
    long long total_vout = 0;
    int valid_samples = 0;
    int vout = 0;
    
    // 采集多个样本
    for (int i = 0; i < R0_CALIBRATION_SAMPLES; i++) {
        vout = gm_502b_read_voltage();
        
        // 丢弃前几个不稳定的样本
        if (i >= R0_CALIBRATION_DISCARD) {
            total_vout += vout;
            valid_samples++;
        }
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    if (valid_samples > 0) {
        float avg_vout = (float)total_vout / valid_samples;
        float new_r0 = RL_OHM * (VCC_MV - avg_vout) / avg_vout;
        
        ESP_LOGI(TAG, "标定完成: 计算出的新 R0=%.1f Ω, 平均电压: %.1f mV", new_r0, avg_vout);
        
        // 检查R0是否在合理范围内
        if (new_r0 < R0_PLAUSIBLE_MIN || new_r0 > R0_PLAUSIBLE_MAX) {
            ESP_LOGE(TAG, "新R0值 (%.1f) 超出合理范围，本次标定无效", new_r0);
            return;
        }
        
        R0 = new_r0;
        save_r0_to_nvs(R0);
    } else {
        ESP_LOGE(TAG, "R0标定失败，没有有效的采样点");
    }
}

/**
 * @brief 检查是否已校准
 */
bool gm_502b_is_calibrated(void)
{
    return (R0 > 0);
}

/**
 * @brief 滑动平均滤波器更新
 */
static int sma_filter_update(int new_value)
{
    sma_sum -= sma_buffer[sma_idx];
    sma_buffer[sma_idx] = new_value;
    sma_sum += new_value;
    sma_idx = (sma_idx + 1) % SMA_WINDOW_SIZE;
    
    if (sma_count < SMA_WINDOW_SIZE) {
        sma_count++;
    }
    
    return sma_sum / sma_count;
}

/**
 * @brief 保存R0值到NVS
 */
static esp_err_t save_r0_to_nvs(float r0_value)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS打开失败 (%s)", esp_err_to_name(err));
        return err;
    }
    
    err = nvs_set_blob(my_handle, NVS_R0_KEY, &r0_value, sizeof(r0_value));
    if (err == ESP_OK) {
        err = nvs_commit(my_handle);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "成功将R0值 (%.1f) 保存到NVS", r0_value);
        }
    }
    
    nvs_close(my_handle);
    return err;
}

/**
 * @brief 从NVS加载R0值
 */
static esp_err_t load_r0_from_nvs(void)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS打开失败 (%s)", esp_err_to_name(err));
        return err;
    }
    
    float loaded_r0 = -1.0f;
    size_t required_size = sizeof(loaded_r0);
    err = nvs_get_blob(my_handle, NVS_R0_KEY, &loaded_r0, &required_size);
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "成功从NVS加载历史R0值: %.1f Ω", loaded_r0);
        
        if (loaded_r0 >= R0_PLAUSIBLE_MIN && loaded_r0 <= R0_PLAUSIBLE_MAX) {
            ESP_LOGI(TAG, "历史R0值在合理范围内，予以采纳");
            R0 = loaded_r0;
        } else {
            ESP_LOGE(TAG, "历史R0值 (%.1f) 超出合理范围，予以丢弃并从NVS中删除!", loaded_r0);
            R0 = -1.0f;
            
            esp_err_t erase_err = nvs_erase_key(my_handle, NVS_R0_KEY);
            if (erase_err == ESP_OK) {
                nvs_commit(my_handle);
                ESP_LOGI(TAG, "已从NVS中删除无效R0值");
            }
            err = ESP_FAIL;
        }
    } else if (err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "NVS中无R0值，保持未标定状态");
        R0 = -1.0f;
    } else {
        ESP_LOGW(TAG, "从NVS读取R0时发生错误 (%s)", esp_err_to_name(err));
        R0 = -1.0f;
    }
    
    nvs_close(my_handle);
    return err;
}

/**
 * @brief ADC校准初始化
 */
static bool adc_calibration_init(adc_unit_t unit, adc_channel_t channel, 
                                 adc_atten_t atten, adc_cali_handle_t *out_handle)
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
    if (ret == ESP_OK) {
        calibrated = true;
    }
    
    *out_handle = handle;
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "ADC校准成功 (Curve Fitting)");
    } else if (ret == ESP_ERR_NOT_SUPPORTED) {
        ESP_LOGW(TAG, "eFuse中未烧录校准值，跳过软件校准");
    } else {
        ESP_LOGE(TAG, "ADC校准失败: %s", esp_err_to_name(ret));
    }
    
    return calibrated;
}

/**
 * @brief 酒精浓度读取任务
 */
void gm_502b_reading_task(void *pvParameters)
{
    ESP_LOGI(TAG, "酒精浓度读取任务启动");
    
    // 检查是否已校准
    if (!gm_502b_is_calibrated()) {
        ESP_LOGW(TAG, "传感器未校准，将使用备用R0值: %.1f", R0_FALLBACK_VALUE);
        R0 = R0_FALLBACK_VALUE;
    }
    
    // 清空滤波缓冲区
    memset(sma_buffer, 0, sizeof(sma_buffer));
    sma_sum = 0;
    sma_idx = 0;
    sma_count = 0;
    
    while (1) {
        // 读取原始电压
        int voltage_mv = gm_502b_read_voltage();

        // 滤波处理
        int filtered_mv = sma_filter_update(voltage_mv);

        // 转换为PPM
        float ppm = gm_502b_voltage_to_ppm(filtered_mv);
        
        // 串口输出
        ESP_LOGI(TAG, "原始电压: %d mV | 滤波后: %d mV | 酒精浓度: %.2f ppm", 
                 voltage_mv, filtered_mv, ppm);
        
        // 200ms采样间隔
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}