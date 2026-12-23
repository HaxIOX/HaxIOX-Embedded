/*
 * ICM42688六轴传感器读取程序
 * ESP-IDF 5.4.2版本
 *
 * 硬件连接:
 * ICM42688 VCC  -> ESP32 3.3V
 * ICM42688 GND  -> ESP32 GND
 * ICM42688 SDA  -> ESP32 GPIO21
 * ICM42688 SCL  -> ESP32 GPIO22
 */

// #include <stdio.h>
// #include <stdint.h>
// #include <math.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "driver/i2c.h"
// #include "esp_log.h"
// #include "esp_err.h"

// // ================== 配置参数 ==================
// static const char *TAG = "ICM42688";

// // I2C配置
// #define I2C_MASTER_SCL_IO           13        // SCL引脚
// #define I2C_MASTER_SDA_IO           14        // SDA引脚
// #define I2C_MASTER_NUM              0         // I2C端口
// #define I2C_MASTER_FREQ_HZ          400000    // 400kHz
// #define I2C_MASTER_TIMEOUT_MS       1000

// // ICM42688配置
// #define ICM42688_I2C_ADDR           0x68      // I2C地址
// #define ICM42688_WHO_AM_I_VALUE     0x47      // 设备ID

// // ================== 寄存器定义 ==================
// #define REG_WHO_AM_I                0x75
// #define REG_PWR_MGMT0               0x4E
// #define REG_GYRO_CONFIG0            0x4F
// #define REG_ACCEL_CONFIG0           0x50
// #define REG_TEMP_DATA1              0x1D
// #define REG_TEMP_DATA0              0x1E
// #define REG_ACCEL_DATA_X1           0x1F
// #define REG_GYRO_DATA_X1            0x25

// // ================== 全局变量 ==================
// typedef struct {
//     float accel_x, accel_y, accel_z;    // 加速度 (g)
//     float gyro_x, gyro_y, gyro_z;       // 角速度 (dps)
//     float temperature;                   // 温度 (℃)
// } sensor_data_t;

// // ================== I2C通信函数 ==================
// esp_err_t i2c_init(void)
// {
//     i2c_config_t conf = {
//         .mode = I2C_MODE_MASTER,
//         .sda_io_num = I2C_MASTER_SDA_IO,
//         .scl_io_num = I2C_MASTER_SCL_IO,
//         .sda_pullup_en = GPIO_PULLUP_ENABLE,
//         .scl_pullup_en = GPIO_PULLUP_ENABLE,
//         .master.clk_speed = I2C_MASTER_FREQ_HZ,
//     };

//     ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
//     return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
// }

// esp_err_t icm42688_write_byte(uint8_t reg, uint8_t data)
// {
//     uint8_t buf[2] = {reg, data};
//     return i2c_master_write_to_device(I2C_MASTER_NUM, ICM42688_I2C_ADDR,
//                                      buf, 2, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
// }

// esp_err_t icm42688_read_bytes(uint8_t reg, uint8_t *data, size_t len)
// {
//     return i2c_master_write_read_device(I2C_MASTER_NUM, ICM42688_I2C_ADDR,
//                                        &reg, 1, data, len, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
// }

// // ================== ICM42688驱动函数 ==================
// esp_err_t icm42688_init(void)
// {
//     uint8_t who_am_i;

//     ESP_LOGI(TAG, "正在初始化ICM42688...");

//     // 1. 检查设备ID
//     ESP_ERROR_CHECK(icm42688_read_bytes(REG_WHO_AM_I, &who_am_i, 1));
//     if (who_am_i != ICM42688_WHO_AM_I_VALUE) {
//         ESP_LOGE(TAG, "设备ID错误: 0x%02X, 期望: 0x%02X", who_am_i, ICM42688_WHO_AM_I_VALUE);
//         return ESP_ERR_NOT_FOUND;
//     }
//     ESP_LOGI(TAG, "设备检测成功, ID: 0x%02X", who_am_i);

//     // 2. 软件复位
//     ESP_ERROR_CHECK(icm42688_write_byte(REG_PWR_MGMT0, 0x00));
//     vTaskDelay(pdMS_TO_TICKS(100));

//     // 3. 启用加速度计和陀螺仪 (低噪声模式)
//     ESP_ERROR_CHECK(icm42688_write_byte(REG_PWR_MGMT0, 0x0F));
//     vTaskDelay(pdMS_TO_TICKS(100));

//     // 4. 配置陀螺仪: ±2000dps, ODR=1kHz
//     ESP_ERROR_CHECK(icm42688_write_byte(REG_GYRO_CONFIG0, 0x06));

//     // 5. 配置加速度计: ±16g, ODR=1kHz
//     ESP_ERROR_CHECK(icm42688_write_byte(REG_ACCEL_CONFIG0, 0x06));

//     vTaskDelay(pdMS_TO_TICKS(100));
//     ESP_LOGI(TAG, "ICM42688初始化完成");
//     return ESP_OK;
// }

// esp_err_t icm42688_read_all_data(sensor_data_t *data)
// {
//     uint8_t raw_data[14];  // 温度2字节 + 加速度6字节 + 陀螺仪6字节

//     // 从温度寄存器开始连续读取14字节
//     ESP_ERROR_CHECK(icm42688_read_bytes(REG_TEMP_DATA1, raw_data, 14));

//     // 解析温度数据 (单位: ℃)
//     int16_t temp_raw = (int16_t)((raw_data[0] << 8) | raw_data[1]);
//     data->temperature = (temp_raw / 132.48f) + 25.0f;

//     // 解析加速度数据 (单位: g, 量程±16g)
//     int16_t accel_raw[3];
//     accel_raw[0] = (int16_t)((raw_data[2] << 8) | raw_data[3]);   // X轴
//     accel_raw[1] = (int16_t)((raw_data[4] << 8) | raw_data[5]);   // Y轴
//     accel_raw[2] = (int16_t)((raw_data[6] << 8) | raw_data[7]);   // Z轴

//     float accel_scale = 16.0f / 32768.0f;  // ±16g量程
//     data->accel_x = accel_raw[0] * accel_scale;
//     data->accel_y = accel_raw[1] * accel_scale;
//     data->accel_z = accel_raw[2] * accel_scale;

//     // 解析陀螺仪数据 (单位: dps, 量程±2000dps)
//     int16_t gyro_raw[3];
//     gyro_raw[0] = (int16_t)((raw_data[8] << 8) | raw_data[9]);    // X轴
//     gyro_raw[1] = (int16_t)((raw_data[10] << 8) | raw_data[11]);  // Y轴
//     gyro_raw[2] = (int16_t)((raw_data[12] << 8) | raw_data[13]);  // Z轴

//     float gyro_scale = 2000.0f / 32768.0f;  // ±2000dps量程
//     data->gyro_x = gyro_raw[0] * gyro_scale;
//     data->gyro_y = gyro_raw[1] * gyro_scale;
//     data->gyro_z = gyro_raw[2] * gyro_scale;

//     return ESP_OK;
// }

// // ================== 数据处理函数 ==================
// void calculate_attitude(sensor_data_t *data, float *roll, float *pitch)
// {
//     // 计算俯仰角和横滚角 (单位: 度)
//     *roll = atan2(data->accel_y, sqrt(data->accel_x * data->accel_x + data->accel_z * data->accel_z)) * 180.0f / M_PI;
//     *pitch = atan2(-data->accel_x, sqrt(data->accel_y * data->accel_y + data->accel_z * data->accel_z)) * 180.0f / M_PI;
// }

// // ================== 主任务 ==================
// void sensor_task(void *pvParameters)
// {
//     sensor_data_t sensor_data;
//     float roll, pitch;
//     uint32_t sample_count = 0;

//     ESP_LOGI(TAG, "传感器数据读取任务已启动");

//     while (1) {
//         // 读取传感器数据
//         if (icm42688_read_all_data(&sensor_data) == ESP_OK) {
//             sample_count++;

//             // 计算姿态角
//             calculate_attitude(&sensor_data, &roll, &pitch);

//             // 打印详细数据 (每5次采样打印一次详细信息)
//             if (sample_count % 5 == 0) {
//                 printf("\n========== 传感器数据 #%lu ==========\n", sample_count);
//                 printf("温度: %.2f ℃\n", sensor_data.temperature);
//                 printf("加速度(g): X=%.3f, Y=%.3f, Z=%.3f\n",
//                        sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z);
//                 printf("陀螺仪(dps): X=%.3f, Y=%.3f, Z=%.3f\n",
//                        sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z);
//                 printf("姿态角(度): Roll=%.1f, Pitch=%.1f\n", roll, pitch);
//                 printf("=====================================\n");
//             } else {
//                 // 简化输出
//                 printf("Accel: X=%6.3f Y=%6.3f Z=%6.3f | Gyro: X=%7.2f Y=%7.2f Z=%7.2f | T=%.1f℃\n",
//                        sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z,
//                        sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z,
//                        sensor_data.temperature);
//             }
//         } else {
//             ESP_LOGE(TAG, "读取传感器数据失败");
//         }

//         vTaskDelay(pdMS_TO_TICKS(200));  // 100ms读取一次，10Hz采样
//     }
// }

// // ================== 主程序 ==================
// void app_main(void)
// {
//     printf("\n");
//     printf("======================================\n");
//     printf("        ICM42688 传感器演示程序       \n");
//     printf("         ESP-IDF 5.4.2 版本          \n");
//     printf("======================================\n");

//     // 初始化I2C
//     ESP_LOGI(TAG, "初始化I2C总线...");
//     ESP_ERROR_CHECK(i2c_init());
//     ESP_LOGI(TAG, "I2C初始化成功");

//     // 初始化ICM42688
//     if (icm42688_init() != ESP_OK) {
//         ESP_LOGE(TAG, "ICM42688初始化失败!");
//         return;
//     }

//     // 等待传感器稳定
//     ESP_LOGI(TAG, "传感器稳定中...");
//     vTaskDelay(pdMS_TO_TICKS(500));

//     // 创建传感器读取任务
//     xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);

//     ESP_LOGI(TAG, "程序启动成功! 开始读取传感器数据...");
//     printf("\n提示: 移动开发板可以看到数据变化\n\n");
// }

/*
 * SPDX-FileCopyrightText: 2022-2023 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "soc/soc_caps.h"
// #include "esp_log.h"
// #include "esp_adc/adc_oneshot.h"
// #include "esp_adc/adc_cali.h"
// #include "esp_adc/adc_cali_scheme.h"
// #include "driver/gpio.h"
// #include "math.h"
// const static char *TAG = "EXAMPLE";

// #define EXAMPLE_ADC1_CHAN0 ADC_CHANNEL_3

// #define EXAMPLE_ADC_ATTEN ADC_ATTEN_DB_12

// static int adc_raw[2][10];
// static int voltage[2][10];
// static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle);
// static void example_adc_calibration_deinit(adc_cali_handle_t handle);

// void app_main(void)
// {

//     // 2) 配置输出：bat_control 初始上电（1）
//     gpio_config_t out_conf = {
//         .pin_bit_mask = (1ULL << GPIO_NUM_9),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE};
//     ESP_ERROR_CHECK(gpio_config(&out_conf));
//     ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_9, 1));
//     // 初始化电源控制引脚
//     gpio_config_t io_conf = {
//         .pin_bit_mask = (1ULL << GPIO_NUM_7),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE};
//     gpio_config(&io_conf);
//     gpio_set_level(GPIO_NUM_7, 0);
//     //-------------ADC1 Init---------------//
//     adc_oneshot_unit_handle_t adc1_handle;
//     adc_oneshot_unit_init_cfg_t init_config1 = {
//         .unit_id = ADC_UNIT_1,
//     };
//     ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

//     //-------------ADC1 Config---------------//
//     adc_oneshot_chan_cfg_t config = {
//         .atten = EXAMPLE_ADC_ATTEN,
//         .bitwidth = ADC_BITWIDTH_DEFAULT,
//     };
//     ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, EXAMPLE_ADC1_CHAN0, &config));

//     //-------------ADC1 Calibration Init---------------//
//     adc_cali_handle_t adc1_cali_chan0_handle = NULL;
//     adc_cali_handle_t adc1_cali_chan1_handle = NULL;
//     bool do_calibration1_chan0 = example_adc_calibration_init(ADC_UNIT_1, EXAMPLE_ADC1_CHAN0, EXAMPLE_ADC_ATTEN, &adc1_cali_chan0_handle);


//     while (1)
//     {
//         ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, EXAMPLE_ADC1_CHAN0, &adc_raw[0][0]));
//         ESP_LOGI(TAG, "ADC%d Channel[%d] Raw Data: %d", ADC_UNIT_1 + 1, EXAMPLE_ADC1_CHAN0, adc_raw[0][0]);
//         if (do_calibration1_chan0)
//         {
//             ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_chan0_handle, adc_raw[0][0], &voltage[0][0]));
//             ESP_LOGI(TAG, "ADC%d Channel[%d] Cali Voltage: %d mV", ADC_UNIT_1 + 1, EXAMPLE_ADC1_CHAN0, voltage[0][0]);
//         }
//        

//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }

//     // Tear Down
//     ESP_ERROR_CHECK(adc_oneshot_del_unit(adc1_handle));
//     if (do_calibration1_chan0)
//     {
//         example_adc_calibration_deinit(adc1_cali_chan0_handle);
//     }
   
// }
// static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle)
// {
//     adc_cali_handle_t handle = NULL;
//     esp_err_t ret = ESP_FAIL;
//     bool calibrated = false;
//     if (!calibrated)
//     {
//         ESP_LOGI(TAG, "calibration scheme version is %s", "Curve Fitting");
//         adc_cali_curve_fitting_config_t cali_config = {
//             .unit_id = unit,
//             .chan = channel,
//             .atten = atten,
//             .bitwidth = ADC_BITWIDTH_DEFAULT,
//         };
//         ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
//         if (ret == ESP_OK)
//         {
//             calibrated = true;
//         }
//     }
//     *out_handle = handle;
//     if (ret == ESP_OK)
//     {
//         ESP_LOGI(TAG, "Calibration Success");
//     }
//     else if (ret == ESP_ERR_NOT_SUPPORTED || !calibrated)
//     {
//         ESP_LOGW(TAG, "eFuse not burnt, skip software calibration");
//     }
//     else
//     {
//         ESP_LOGE(TAG, "Invalid arg or no memory");
//     }

//     return calibrated;
// }

// static void example_adc_calibration_deinit(adc_cali_handle_t handle)
// {
//     ESP_LOGI(TAG, "deregister %s calibration scheme", "Curve Fitting");
//     ESP_ERROR_CHECK(adc_cali_delete_scheme_curve_fitting(handle));
// }


// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <math.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "soc/soc_caps.h"
// #include "esp_log.h"
// #include "esp_adc/adc_oneshot.h"
// #include "esp_adc/adc_cali.h"
// #include "esp_adc/adc_cali_scheme.h"
// #include "driver/gpio.h"

// static const char *TAG = "EXAMPLE";

// /* ====== 硬件/模型参数 ====== */
// #define EXAMPLE_ADC1_CHAN0   ADC_CHANNEL_3     // 依你原接法
// #define EXAMPLE_ADC_ATTEN    ADC_ATTEN_DB_12   // 量程到 3.3V

// static const float VCC_mV   = 3300.0f;         // 分压供电（mV）
// static const float RL_OHM   = 20000.0f;        // 20 kΩ
// static const float R0_OHM   = 52600.0f;        // 52.6 kΩ（按你空气 0.909V 得出的R0）
// /* 拟合系数：C = k * (Rs/R0)^a  （1–100 ppm）*/
// static const float FIT_K    = 1.1174f;
// static const float FIT_A    = -2.1869f;
// #define SMA_N 8
// /* ====== 前置声明 ====== */
// static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel,
//                                          adc_atten_t atten, adc_cali_handle_t *out_handle);
// static void example_adc_calibration_deinit(adc_cali_handle_t handle);

// /* 由mV计算ppm */
// static float ethanol_ppm_from_Vout_mV(int vout_mV) {
//     if (vout_mV <= 0 || vout_mV >= (int)VCC_mV) return 0.0f;   // 防止分母为0/越界
//     float Vout = (float)vout_mV;
//     float Rs   = RL_OHM * (VCC_mV - Vout) / Vout;              // Rs = RL*(Vc-Vout)/Vout
//     if (R0_OHM <= 0.0f) return 0.0f;
//     float ratio = Rs / R0_OHM;                                 // Rs/R0
//     if (ratio <= 0.0f) return 0.0f;
//     return FIT_K * powf(ratio, FIT_A);                         // ppm
// }

// /* 简易滑动平均（窗口N） */
// static int sma_update(int x, int *buf, int *sum, int *idx, int *count, int N) {
//     if (N <= 1) return x;
//     *sum -= buf[*idx];
//     buf[*idx] = x;
//     *sum += x;
//     *idx = (*idx + 1) % N;
//     if (*count < N) (*count)++;
//     return *sum / *count;
// }

// void app_main(void)
// {
//     /* 可选：上电控制引脚（保持你原代码逻辑） */
//     gpio_config_t out_conf = {
//         .pin_bit_mask = (1ULL << GPIO_NUM_9),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE
//     };
//     ESP_ERROR_CHECK(gpio_config(&out_conf));
//     ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_9, 1));

//     gpio_config_t io_conf = {
//         .pin_bit_mask = (1ULL << GPIO_NUM_7),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE
//     };
//     ESP_ERROR_CHECK(gpio_config(&io_conf));
//     ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_7, 0));

//     /* ADC1 初始化与通道配置 */
//     adc_oneshot_unit_handle_t adc1_handle;
//     adc_oneshot_unit_init_cfg_t init_config1 = { .unit_id = ADC_UNIT_1 };
//     ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

//     adc_oneshot_chan_cfg_t config = {
//         .atten = EXAMPLE_ADC_ATTEN,
//         .bitwidth = ADC_BITWIDTH_DEFAULT,
//     };
//     ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, EXAMPLE_ADC1_CHAN0, &config));

//     /* 校准 */
//     adc_cali_handle_t cali = NULL;
//     bool do_cali = example_adc_calibration_init(ADC_UNIT_1, EXAMPLE_ADC1_CHAN0,
//                                                 EXAMPLE_ADC_ATTEN, &cali);

//     /* 滑动平均缓冲 */

//     int buf[SMA_N] = {0};
//     int sum = 0, idx = 0, cnt = 0;

//     while (1) {
//         int raw = 0;
//         ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, EXAMPLE_ADC1_CHAN0, &raw));

//         int mv = 0;
//         if (do_cali) {
//             ESP_ERROR_CHECK(adc_cali_raw_to_voltage(cali, raw, &mv)); // mV
//         } else {
//             // 若未校准，可用经验换算，但精度下降；这里直接用原码占位
//             mv = raw; // TODO: 换成你的备用换算
//         }

//         int mv_filt = sma_update(mv, buf, &sum, &idx, &cnt, SMA_N);
//         float ppm = ethanol_ppm_from_Vout_mV(mv_filt);

//         // 便于调试：计算一次当前 Rs 与 ratio
//         float Vout = (float)mv_filt;
//         float Rs   = RL_OHM * (VCC_mV - Vout) / Vout;
//         float ratio = (R0_OHM > 0.0f) ? (Rs / R0_OHM) : 0.0f;

//         ESP_LOGI(TAG, "raw=%d, Vout=%d mV (filt=%d), Rs=%.1f kΩ, ratio=%.3f, ethanol=%.2f ppm",
//                  raw, mv, mv_filt, Rs/1000.0f, ratio, ppm);

//         vTaskDelay(pdMS_TO_TICKS(500));
//     }
// }

// /* ====== 校准封装（官方示例样式） ====== */
// static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel,
//                                          adc_atten_t atten, adc_cali_handle_t *out_handle)
// {
//     adc_cali_handle_t handle = NULL;
//     esp_err_t ret = ESP_FAIL;
//     bool calibrated = false;

//     adc_cali_curve_fitting_config_t cali_config = {
//         .unit_id = unit,
//         .chan = channel,
//         .atten = atten,
//         .bitwidth = ADC_BITWIDTH_DEFAULT,
//     };
//     ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
//     if (ret == ESP_OK) {
//         calibrated = true;
//         ESP_LOGI(TAG, "Calibration Success (Curve Fitting)");
//     } else if (ret == ESP_ERR_NOT_SUPPORTED) {
//         ESP_LOGW(TAG, "eFuse not burnt, skip software calibration");
//     } else {
//         ESP_LOGE(TAG, "Calibration failed: %s", esp_err_to_name(ret));
//     }

//     *out_handle = handle;
//     return calibrated;
// }

// static void example_adc_calibration_deinit(adc_cali_handle_t handle)
// {
//     ESP_LOGI(TAG, "deregister Curve Fitting calibration");
//     ESP_ERROR_CHECK(adc_cali_delete_scheme_curve_fitting(handle));
// }




/**
 * @file main.c
 * @brief Standalone ICM-42688 Gyroscope Magnitude Test Demo
 *
 * This is a self-contained project to help determine the stationary threshold
 * for the ICM-42688 IMU. It includes all necessary driver functions.
 *
 * Instructions:
 * 1. Create a new ESP-IDF project.
 * 2. Replace the content of your main/main.c with this entire file.
 * 3. Build, flash, and monitor the device.
 * 4. Observe the "Gyro Magnitude" output in the serial monitor.
 * a. Let the device sit perfectly still on a table to find the max noise level.
 * b. Gently move the device to see the magnitude during motion.
 * c. Choose a threshold that is 2-3x the max noise level.
 */

#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_err.h"

static const char *TAG = "IMU_DEMO";

// ====================================================================
// 1. IMU 配置常量 (来自您的 imu.h)
// ====================================================================
#define I2C_MASTER_SCL_IO           13          // I2C SCL 引脚
#define I2C_MASTER_SDA_IO           14          // I2C SDA 引脚
#define I2C_MASTER_NUM              I2C_NUM_0   // I2C 端口号
#define I2C_MASTER_FREQ_HZ          400000      // I2C 时钟频率
#define I2C_MASTER_TIMEOUT_MS       1000

#define ICM42688_I2C_ADDR           0x68        // IMU I2C 地址
#define ICM42688_WHO_AM_I_VALUE     0x47        // WHO_AM_I 寄存器的期望值

// --- 寄存器地址 ---
#define REG_WHO_AM_I                0x75
#define REG_PWR_MGMT0               0x4E
#define REG_GYRO_CONFIG0            0x4F
#define REG_ACCEL_CONFIG0           0x50
#define REG_TEMP_DATA1              0x1D
#define REG_ACCEL_DATA_X1           0x1F
#define REG_GYRO_DATA_X1            0x25

// ====================================================================
// 2. 数据结构定义
// ====================================================================
typedef struct
{
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    float temperature;
    float roll, pitch, yaw; // Yaw 仅为相对值且会漂移
} sensor_data_t;


// ====================================================================
// 3. 底层驱动函数 (来自您的 imu.c)
// ====================================================================

/**
 * @brief 通过 I2C 向 ICM42688 写入一个字节
 */
static esp_err_t icm42688_write_byte(uint8_t reg, uint8_t data)
{
    uint8_t write_buf[2] = {reg, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, ICM42688_I2C_ADDR, write_buf, sizeof(write_buf), pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
}

/**
 * @brief 通过 I2C 从 ICM42688 读取多个字节
 */
static esp_err_t icm42688_read_bytes(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, ICM42688_I2C_ADDR, &reg, 1, data, len, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
}

/**
 * @brief 初始化I2C总线
 */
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
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) {
        return err;
    }
    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

/**
 * @brief 初始化 ICM42688 传感器
 */
esp_err_t icm42688_init(void)
{
    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI(TAG, "I2C master a ser iniciado com sucesso");

    uint8_t who_am_i;
    vTaskDelay(pdMS_TO_TICKS(100));

    // 1. 检查设备ID
    esp_err_t err = icm42688_read_bytes(REG_WHO_AM_I, &who_am_i, 1);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao ler o registrador WHO_AM_I: %s", esp_err_to_name(err));
        return err;
    }
    if (who_am_i != ICM42688_WHO_AM_I_VALUE)
    {
        ESP_LOGE(TAG, "ID do dispositivo incorreto: 0x%02X, esperado: 0x%02X", who_am_i, ICM42688_WHO_AM_I_VALUE);
        return ESP_ERR_NOT_FOUND;
    }
    ESP_LOGI(TAG, "Dispositivo detectado com sucesso, ID: 0x%02X", who_am_i);

    // 2. 软件复位 (可选，但推荐)
    ESP_ERROR_CHECK(icm42688_write_byte(0x4E, 0x00)); // 先写入0x00到PWR_MGMT0
    vTaskDelay(pdMS_TO_TICKS(100));

    // 3. 启用加速度计和陀螺仪 (低噪声模式)
    ESP_ERROR_CHECK(icm42688_write_byte(REG_PWR_MGMT0, 0x0F));
    vTaskDelay(pdMS_TO_TICKS(100));

    // 4. 配置陀螺仪: ±2000dps, ODR=1kHz
    ESP_ERROR_CHECK(icm42688_write_byte(REG_GYRO_CONFIG0, 0x06));

    // 5. 配置加速度计: ±16g, ODR=1kHz
    ESP_ERROR_CHECK(icm42688_write_byte(REG_ACCEL_CONFIG0, 0x06));
    
    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_OK;
}

/**
 * @brief 读取所有传感器数据
 */
esp_err_t icm42688_read_all_data(sensor_data_t *data)
{
    uint8_t raw_data[14];
    esp_err_t ret = icm42688_read_bytes(REG_TEMP_DATA1, raw_data, 14);
    if (ret != ESP_OK) {
        return ret;
    }

    // 温度转换
    int16_t temp_raw = (int16_t)((raw_data[0] << 8) | raw_data[1]);
    data->temperature = (temp_raw / 132.48f) + 25.0f;

    // 加速度转换
    int16_t accel_raw[3];
    accel_raw[0] = (int16_t)((raw_data[2] << 8) | raw_data[3]); // X
    accel_raw[1] = (int16_t)((raw_data[4] << 8) | raw_data[5]); // Y
    accel_raw[2] = (int16_t)((raw_data[6] << 8) | raw_data[7]); // Z
    float accel_scale = 16.0f / 32768.0f; //  ±16g 量程
    data->accel_x = accel_raw[0] * accel_scale;
    data->accel_y = accel_raw[1] * accel_scale;
    data->accel_z = accel_raw[2] * accel_scale;

    // 陀螺仪转换
    int16_t gyro_raw[3];
    gyro_raw[0] = (int16_t)((raw_data[8] << 8) | raw_data[9]);   // X
    gyro_raw[1] = (int16_t)((raw_data[10] << 8) | raw_data[11]); // Y
    gyro_raw[2] = (int16_t)((raw_data[12] << 8) | raw_data[13]); // Z
    float gyro_scale = 2000.0f / 32768.0f; // ±2000dps 量程
    data->gyro_x = gyro_raw[0] * gyro_scale;
    data->gyro_y = gyro_raw[1] * gyro_scale;
    data->gyro_z = gyro_raw[2] * gyro_scale;

    return ESP_OK;
}


// ====================================================================
// 4. 主程序 (app_main)
// ====================================================================

void app_main(void)
{
    ESP_LOGI(TAG, "=======================================");
    ESP_LOGI(TAG, "ICM-42688 陀螺仪静止阈值测试 Demo");
    ESP_LOGI(TAG, "=======================================");

    // 初始化 IMU 传感器
    esp_err_t ret = icm42688_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "IMU 初始化失败，程序将在此挂起。");
        while(1) { vTaskDelay(1000); } // 挂起
    }

    ESP_LOGI(TAG, "IMU 初始化成功，开始读取数据...");
    ESP_LOGI(TAG, "请先将设备完全静止放置在桌面上，观察数值...");

    sensor_data_t sensor_data;

    while (1)
    {
        // 从 IMU 读取所有传感器数据
        if (icm42688_read_all_data(&sensor_data) == ESP_OK)
        {
            // 提取陀螺仪三轴数据
            float gx = sensor_data.gyro_x;
            float gy = sensor_data.gyro_y;
            float gz = sensor_data.gyro_z;

            // 计算陀螺仪三轴向量的模长（总角速度幅度）
            float magnitude = sqrtf(gx*gx + gy*gy + gz*gz);

            // 将计算出的幅度值打印到串口
            // %.4f 表示打印浮点数并保留4位小数
            ESP_LOGI(TAG, "Gyro Magnitude: %.4f dps", magnitude);
        }
        else
        {
            ESP_LOGE(TAG, "读取 IMU 数据失败");
        }

        // 每 500ms 读取并打印一次，方便观察
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}