#pragma once
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/timers.h"
#include "cJSON.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "soc/soc_caps.h"
#include "esp_err.h"
// GM-502B酒精传感器引脚定义
// #define GM_502B_ANALOG_PIN  ADC_CHANNEL_3  // GPIO4对应ADC1_CH3
#define GM_502B_PWR_PIN GPIO_NUM_7 // 电源控制引脚
#define SF6025_PIN GPIO_NUM_5      // 电源控制引脚

// ADC 配置
#define ADC_UNIT ADC_UNIT_1 // 使用 ADC 单元 1

#define GM_502B_ADC_CHANNEL ADC_CHANNEL_3
// #define EXAMPLE_ADC1_CHAN0 ADC_CHANNEL_3
#define EXAMPLE_ADC_ATTEN ADC_ATTEN_DB_12

// 传感器参数配置
#define VCC_MV 3300.0f              // 电源电压（毫伏）
#define RL_OHM 10000.0f             // 负载电阻（欧姆）
#define FIT_K 465.7f                // 拟合曲线系数K
#define FIT_A -2.218f               // 拟合曲线指数A
#define MAX_PPM_OUTPUT 10000.0f     // 最大PPM输出值

// R0校准参数
#define R0_CALIBRATION_SAMPLES 50   // R0校准采样总数
#define R0_CALIBRATION_DISCARD 5    // R0校准丢弃前N个样本
#define R0_PLAUSIBLE_MIN 1000.0f    // R0合理范围最小值（欧姆）
#define R0_PLAUSIBLE_MAX 50000.0f   // R0合理范围最大值（欧姆）
#define R0_FALLBACK_VALUE 10000.0f  // R0备用值（欧姆）

// 滑动平均滤波器参数
#define SMA_WINDOW_SIZE 10          // 滑动平均窗口大小

// NVS存储参数
#define NVS_NAMESPACE "gm502b"      // NVS命名空间
#define NVS_R0_KEY "r0_value"       // R0值存储键

// gm_502b.c (全局变量区)

// 传感器控制消息类型
typedef enum
{
    SENSOR_CMD_POWER_ON,
    SENSOR_CMD_POWER_OFF,
    SENSOR_CMD_START_UPLOAD,
    SENSOR_CMD_STOP_UPLOAD,
    SENSOR_CMD_AIRFLOW_DETECTED, // 新增
    SENSOR_CMD_AIRFLOW_STOPPED,  // 新增
    SENSOR_CMD_READ_DATA,
    SENSOR_CMD_WARMUP_COMPLETE,
    SENSOR_CMD_RECALIBRATE_R0,
} sensor_cmd_type_t;

// 传感器控制消息结构
typedef struct
{
    sensor_cmd_type_t cmd_type;
    uint32_t param; // 可选参数
} gm_control_msg_t;

// 传感器状态
typedef enum
{
    SENSOR_STATE_OFF,        // 电源关闭
    SENSOR_STATE_WARMING_UP, // 预热中
    SENSOR_STATE_READY,      // 预热完成，准备上传
    SENSOR_STATE_UPLOADING,   // 正在上传数据
    SENSOR_STATE_CALIBRATING
} sensor_state_t;
typedef struct
{
    bool should_exit;
} upload_task_params_t;

// 全局变量声明
extern QueueHandle_t sensor_control_queue;
extern TimerHandle_t sensor_warmup_timer;

void gm_502b_init(void);
void sf6025_init(void);
void gm_502b_power_on(void);
void gm_502b_power_off(void);
int gm_502b_read_voltage(void);
float gm_502b_read_concentration(int voltage_mv);
void gm_502b_control_task(void *pvParameters);
void warmup_timer_callback(TimerHandle_t xTimer);
void gm_502b_data_upload_task(void *pvParameters);
esp_err_t send_gm_502b_command(sensor_cmd_type_t cmd_type, uint32_t param);
void gm_502b_read(void);
bool sf6025_get_airflow_status(void);

static void example_adc_calibration_deinit(adc_cali_handle_t handle);
float gm_502b_voltage_to_ppm(int voltage_mv);
void gm_502b_calibrate_r0(void);
bool gm_502b_is_calibrated(void);
void gm_502b_reading_task(void *pvParameters);