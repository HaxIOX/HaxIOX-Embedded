#pragma once
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_err.h"
#include <string.h>
#include "mqtt.h"
#include "config_manager.h" 
#include <math.h>   
#define I2C_MASTER_SCL_IO 14
#define I2C_MASTER_SDA_IO 13
#define I2C_MASTER_NUM 0
#define I2C_MASTER_FREQ_HZ 400000
#define I2C_MASTER_TIMEOUT_MS 1000

#define ICM42688_I2C_ADDR 0x68
#define ICM42688_WHO_AM_I_VALUE 0x47

#define REG_WHO_AM_I 0x75
#define REG_PWR_MGMT0 0x4E
#define REG_GYRO_CONFIG0 0x4F
#define REG_ACCEL_CONFIG0 0x50
#define REG_TEMP_DATA1 0x1D
#define REG_TEMP_DATA0 0x1E
#define REG_ACCEL_DATA_X1 0x1F
#define REG_GYRO_DATA_X1 0x25

typedef struct
{
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    float temperature;
    float roll, pitch, yaw;
} sensor_data_t;

// 传感器状态枚举
typedef enum
{
    IMU_STATE_OFF,        // 电源关闭
    IMU_STATE_WARMING_UP, // 预热中
    IMU_STATE_READY,      // 预热完成，准备上传
    IMU_STATE_UPLOADING   // 正在上传数据
} imu_state_t;

// 传感器控制指令类型
typedef enum
{
    IMU_CMD_START_UPLOAD, // 开始上传数据
    IMU_CMD_STOP_UPLOAD,  // 停止上传数据
    IMU_CMD_RESET,        // 重置传感器
    IMU_CMD_CALIBRATE     // 校准传感器
} imu_cmd_type_t;

// 传感器控制消息结构
typedef struct
{
    imu_cmd_type_t cmd_type;
    uint32_t param; // 可选参数
} imu_control_msg_t;

extern TaskHandle_t imu_upload_task_handle;
extern QueueHandle_t imu_data_queue;
extern QueueHandle_t imu_ctrl_queue;

#define UPLOAD_INTERVAL_MS 500 // 1秒上传间隔
esp_err_t i2c_init(void);
esp_err_t icm42688_write_byte(uint8_t reg, uint8_t data);
esp_err_t icm42688_read_bytes(uint8_t reg, uint8_t *data, size_t len);
esp_err_t icm42688_init(void);
// void calculate_attitude(const sensor_data_t *data, float *roll, float *pitch);
esp_err_t icm42688_read_all_data(sensor_data_t *data);
// void calculate_attitude(sensor_data_t *data);
 void calculate_attitude(sensor_data_t *data, float delta_t);
void imu_data_upload_task(void *pvParameters);
void imu_control_task(void *pvParameters);
void imu_read_task(void *pvParameters);
esp_err_t imu_tasks_init(void);
// static sensor_data_t sensor_data;
// static float roll, pitch;