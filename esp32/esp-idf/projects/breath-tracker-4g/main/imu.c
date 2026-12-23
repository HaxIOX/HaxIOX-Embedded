#include "imu.h"
static imu_state_t current_imu_state = IMU_STATE_OFF;
static const char *TAG = "IMU";
TaskHandle_t imu_upload_task_handle = NULL;
QueueHandle_t imu_ctrl_queue;
QueueHandle_t imu_data_queue;
static TaskHandle_t imu_read_task_handle = NULL;


#define STATIONARY_GYRO_THRESHOLD 2.0f  // 静止阈值 (dps)
#define MOTION_CONFIRMATION_PERIOD_MS (5 * 60 * 1000) // 5分钟的运动确认期
static bool s_is_stationary = true;     // 内部维护的静止状态，默认为静止
static uint32_t s_motion_start_time_ms = 0; // 开始运动的时间戳
esp_err_t i2c_init(void)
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
  return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

esp_err_t icm42688_write_byte(uint8_t reg, uint8_t data)
{
  uint8_t buf[2] = {reg, data};
  return i2c_master_write_to_device(I2C_MASTER_NUM, ICM42688_I2C_ADDR,
                                    buf, 2, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

esp_err_t icm42688_read_bytes(uint8_t reg, uint8_t *data, size_t len)
{
  return i2c_master_write_read_device(I2C_MASTER_NUM, ICM42688_I2C_ADDR,
                                      &reg, 1, data, len, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

esp_err_t icm42688_init(void)
{
  uint8_t who_am_i;
  ESP_ERROR_CHECK(i2c_init());
  vTaskDelay(pdMS_TO_TICKS(100));
  // 1. 检查设备ID
  ESP_ERROR_CHECK(icm42688_read_bytes(REG_WHO_AM_I, &who_am_i, 1));
  if (who_am_i != ICM42688_WHO_AM_I_VALUE)
  {
    ESP_LOGE(TAG, "设备ID错误: 0x%02X, 期望: 0x%02X", who_am_i, ICM42688_WHO_AM_I_VALUE);
    return ESP_ERR_NOT_FOUND;
  }
  ESP_LOGI(TAG, "设备检测成功, ID: 0x%02X", who_am_i);

  // 2. 软件复位
  ESP_ERROR_CHECK(icm42688_write_byte(REG_PWR_MGMT0, 0x00));
  vTaskDelay(pdMS_TO_TICKS(100));

  // 3. 启用加速度计和陀螺仪 (低噪声模式)
  ESP_ERROR_CHECK(icm42688_write_byte(REG_PWR_MGMT0, 0x0F));
  vTaskDelay(pdMS_TO_TICKS(100));

  // 4. 配置陀螺仪: ±2000dps, ODR=1kHz
  ESP_ERROR_CHECK(icm42688_write_byte(REG_GYRO_CONFIG0, 0x06));

  // 5. 配置加速度计: ±16g, ODR=1kHz
  ESP_ERROR_CHECK(icm42688_write_byte(REG_ACCEL_CONFIG0, 0x06));

  vTaskDelay(pdMS_TO_TICKS(100));
  imu_tasks_init();
  return ESP_OK;
}
esp_err_t imu_tasks_init(void)
{
  ESP_LOGI(TAG, "正在初始化IMU队列和任务...");

  // 1. 创建数据队列
  imu_data_queue = xQueueCreate(20, sizeof(sensor_data_t));
  if (imu_data_queue == NULL)
  {
    ESP_LOGE(TAG, "创建IMU数据队列失败");
    return ESP_FAIL;
  }

  // 2. 创建控制队列
  imu_ctrl_queue = xQueueCreate(5, sizeof(command_message_t));
  if (imu_ctrl_queue == NULL)
  {
    ESP_LOGE(TAG, "创建IMU控制队列失败");
    return ESP_FAIL;
  }

  // 3. 创建IMU数据读取任务 (之前缺失)
  // BaseType_t ret = xTaskCreate(imu_read_task, "imu_read_task", 4096, NULL, 5, NULL);
  // if (ret != pdPASS) {
  //     ESP_LOGE(TAG, "创建IMU读取任务失败");
  //     return ESP_FAIL;
  // }

  // 4. 创建IMU控制任务
  BaseType_t ret = xTaskCreate(imu_control_task, "imu_control_task", 4096, NULL, 6, NULL); // 优先级可以高一点
  if (ret != pdPASS)
  {
    ESP_LOGE(TAG, "创建IMU控制任务失败");
    return ESP_FAIL;
  }

  // 5. 设置初始状态为就绪 (之前缺失)
  current_imu_state = IMU_STATE_READY;
  ESP_LOGI(TAG, "IMU模块已就绪");

  return ESP_OK;
}
esp_err_t icm42688_read_all_data(sensor_data_t *data)
{
  uint8_t raw_data[14];
  ESP_ERROR_CHECK(icm42688_read_bytes(REG_TEMP_DATA1, raw_data, 14));
  int16_t temp_raw = (int16_t)((raw_data[0] << 8) | raw_data[1]); // 拼接16位
  data->temperature = (temp_raw / 132.48f) + 25.0f;

  int16_t accel_raw[3];                                       //-32768 to 32767
  accel_raw[0] = (int16_t)((raw_data[2] << 8) | raw_data[3]); // X轴
  accel_raw[1] = (int16_t)((raw_data[4] << 8) | raw_data[5]); // Y轴
  accel_raw[2] = (int16_t)((raw_data[6] << 8) | raw_data[7]); // Z轴

  float accel_scale = 16.0f / 32768.0f;       // ±16g量程
  data->accel_x = accel_raw[0] * accel_scale; // 原始值*比例因子
  data->accel_y = accel_raw[1] * accel_scale;
  data->accel_z = accel_raw[2] * accel_scale;

  int16_t gyro_raw[3];
  gyro_raw[0] = (int16_t)((raw_data[8] << 8) | raw_data[9]);   // X轴
  gyro_raw[1] = (int16_t)((raw_data[10] << 8) | raw_data[11]); // Y轴
  gyro_raw[2] = (int16_t)((raw_data[12] << 8) | raw_data[13]); // Z轴

  float gyro_scale = 2000.0f / 32768.0f; // ±2000dps量程
  data->gyro_x = gyro_raw[0] * gyro_scale;
  data->gyro_y = gyro_raw[1] * gyro_scale;
  data->gyro_z = gyro_raw[2] * gyro_scale;

  return ESP_OK;
}

void calculate_attitude(sensor_data_t *data, float delta_t)
{
  data->roll = atan2(data->accel_y, sqrt(data->accel_x * data->accel_x + data->accel_z * data->accel_z)) * 180.0f / M_PI;
  data->pitch = atan2(-data->accel_x, sqrt(data->accel_y * data->accel_y + data->accel_z * data->accel_z)) * 180.0f / M_PI;


  // 通过对陀螺仪Z轴积分计算相对偏航角
  //这个值会因为积分漂移而迅速失准
  data->yaw += data->gyro_z * delta_t;
  
  // 将yaw限制在-180到180度之间
  if (data->yaw > 180.0f) data->yaw -= 360.0f;
  if (data->yaw < -180.0f) data->yaw += 360.0f;
}

void imu_read_task(void *pvParameters)
{
  sensor_data_t sensor_data;
  // uint32_t sample_count = 0;
  const float delta_t = 1.0f;
  while (1)
  {
    // 读取传感器数据
    if (icm42688_read_all_data(&sensor_data) == ESP_OK)
    {
      // sample_count++;
      // calculate_attitude(&sensor_data);
      calculate_attitude(&sensor_data, delta_t);
      // if (xQueueSend(imu_data_queue, &sensor_data, pdMS_TO_TICKS(100)) != pdPASS)
      // {
      //   ESP_LOGW(TAG, "IMU数据队列满，丢弃数据");
      // }
      // 打印详细数据 (每5次采样打印一次详细信息)
      // if (sample_count % 5 == 0)
      // {
      // printf("\n========== IMU数据 #%lu ==========\n", sample_count);
      // printf("温度: %.2f ℃\n", sensor_data.temperature);
      // printf("加速度(g): X=%.3f, Y=%.3f, Z=%.3f\n",
      //        sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z);
      // printf("陀螺仪(dps): X=%.3f, Y=%.3f, Z=%.3f\n",
      //        sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z);
      // printf("姿态角(度): Roll=%.1f, Pitch=%.1f\n", roll, pitch);
      // printf("=====================================\n");
      // }
      // else
      // {
      //   // 简化输出
      //   printf("Accel: X=%6.3f Y=%6.3f Z=%6.3f | Gyro: X=%7.2f Y=%7.2f Z=%7.2f | T=%.1f℃\n",
      //          sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z,
      //          sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z,
      //          sensor_data.temperature);
      // }

      // 1. 获取当前时刻的原始运动状态
            float gx = sensor_data.gyro_x;
            float gy = sensor_data.gyro_y;
            float gz = sensor_data.gyro_z;
            float magnitude = sqrt(gx*gx + gy*gy + gz*gz);
            bool is_currently_moving = (magnitude >= STATIONARY_GYRO_THRESHOLD);

            // 2. 根据当前原始状态和上一次的最终状态，更新逻辑
            if (is_currently_moving)
            {
                // **当前正在移动**
                if (s_is_stationary) {
                    // 如果之前是静止状态，说明运动刚刚开始
                    if (s_motion_start_time_ms == 0) {
                        // 记录运动开始的时刻
                        ESP_LOGI(TAG, "检测到初始运动，开始5分钟确认计时...");
                        s_motion_start_time_ms = esp_log_timestamp();
                    }

                    // 检查运动是否已持续足够长的时间
                    uint32_t motion_duration_ms = esp_log_timestamp() - s_motion_start_time_ms;
                    if (motion_duration_ms > MOTION_CONFIRMATION_PERIOD_MS) {
                        // 运动已确认超过5分钟，正式将状态切换为“运动”
                        ESP_LOGW(TAG, "运动已持续超过5分钟，正式将状态更新为 [运动]");
                        s_is_stationary = false;
                        
                        // 发送状态变更事件
                        alert_event_t event = {.type = ALERT_EVENT_IMU_STATE_CHANGED, .payload.imu_state_change = {.is_stationary = false}};
                        xQueueSend(alert_queue, &event, 0);
                    }
                }
                // 如果之前已经是“运动”状态，则无需任何操作
            }
            else
            {
                // **当前处于静止**
                s_motion_start_time_ms = 0; // 只要有静止，就重置计时器

                if (!s_is_stationary) {
                    // 如果之前是“运动”状态，现在变为静止，则立即更新状态
                    ESP_LOGI(TAG, "检测到设备恢复静止，立即将状态更新为 [静止]");
                    s_is_stationary = true;
                    
                    // 发送状态变更事件
                    alert_event_t event = {.type = ALERT_EVENT_IMU_STATE_CHANGED, .payload.imu_state_change = {.is_stationary = true}};
                    xQueueSend(alert_queue, &event, 0);
                }
            }
        }
        else
        {
            ESP_LOGE(TAG, "读取IMU数据失败");
        }
        vTaskDelay(pdMS_TO_TICKS(1000)); // 为降低CPU占用，将采样间隔调整为1秒
    // vTaskDelay(pdMS_TO_TICKS(200)); // 100ms读取一次，10Hz采样
  }
}
/**
 * @brief 传感器控制主任务
 */
void imu_control_task(void *pvParameters)
{
  command_message_t received_msg;
  while (1)
  {
    // 等待控制消息
    if (xQueueReceive(imu_ctrl_queue, &received_msg, portMAX_DELAY) == pdTRUE)
    {
      ESP_LOGI(TAG, "IMU收到指令: %d", received_msg.id);

      switch (received_msg.id)
      {
      case CMD_ID_IMU_START_UPLOAD:
        if (current_imu_state == IMU_STATE_READY)
        {
          ESP_LOGI(TAG, "开始数据上传");
          current_imu_state = IMU_STATE_UPLOADING;
          BaseType_t ret_read = xTaskCreate(
              imu_read_task,        // 任务函数
              "imu_read_task",      // 任务名称
              4096,                 // 堆栈大小
              NULL,                 // 参数
              5,                    // 优先级
              &imu_read_task_handle // 任务句柄
          );
          if (ret_read != pdPASS)
          {
            ESP_LOGE(TAG, "创建IMU读取任务失败");
            current_imu_state = IMU_STATE_READY;
            break;
          }
          // 创建数据上传任务
          BaseType_t ret = xTaskCreate(
              imu_data_upload_task,
              "imu_data_upload_task",
              4096,
              NULL,
              4,
              &imu_upload_task_handle);

          if (ret != pdPASS)
          {
            ESP_LOGE(TAG, "创建数据上传任务失败");
            current_imu_state = IMU_STATE_READY;
          }
        }
        else
        {
          ESP_LOGW(TAG, "传感器未准备好，当前状态: %d", current_imu_state);
        }
        break;

      case CMD_ID_IMU_STOP_UPLOAD:
        if (imu_read_task_handle != NULL)
        {
          vTaskDelete(imu_read_task_handle);
          imu_read_task_handle = NULL; // 删除后，将句柄重新设为 NULL，是个好习惯
        }
        if (imu_upload_task_handle != NULL)
        {
          vTaskDelete(imu_upload_task_handle);
          imu_upload_task_handle = NULL;
        }
        break;
        current_imu_state = IMU_STATE_READY;
        ESP_LOGI(TAG, "数据上传已停止，传感器状态重置为就绪");
        break;
      default:
        ESP_LOGW(TAG, "未知的传感器控制指令: %d", received_msg.id);
        break;
      }
    }
  }
}

void imu_data_upload_task(void *pvParameters)
{
  ESP_LOGI(TAG, "IMU数据上传任务启动");
  // 用于接收队列数据的局部变量
  sensor_data_t received_data;
  while (1)
  {
    if (xQueueReceive(imu_data_queue, &received_data, portMAX_DELAY) != pdTRUE)
    {
      ESP_LOGW(TAG, "IMU数据队列空，等待数据");
    }
    // 打包数据为JSON格式
    char json_data[512];
    snprintf(json_data, sizeof(json_data),
             "{"
             "\"device\":\"IMU\","
             //  "\"timestamp\":%lld,"
             //  "\"temperature\":%.2f,"
             "\"accel\":{\"x\":%.3f,\"y\":%.3f,\"z\":%.3f},"
             "\"gyro\":{\"x\":%.3f,\"y\":%.3f,\"z\":%.3f},"
             "\"attitude\":{\"roll\":%.2f,\"pitch\":%.2f}"
             "}",
             //  esp_timer_get_time() / 1000,  // 时间戳(ms)
             //  received_data.temperature,
             received_data.accel_x, received_data.accel_y, received_data.accel_z,
             received_data.gyro_x, received_data.gyro_y, received_data.gyro_z,
             received_data.roll, received_data.pitch);

    if (unified_mqtt_publish("/sensor/imu", json_data) == ESP_OK)
    {
      ESP_LOGI(TAG, "上传数据: %s", json_data);
    }
    else
    {
      ESP_LOGE(TAG, "数据上传失败");
    }
     vTaskDelay(pdMS_TO_TICKS(UPLOAD_INTERVAL_MS));
  }
  
    
   

}