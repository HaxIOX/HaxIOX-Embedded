// #include <driver/i2s.h>

// #define I2S_WS_PIN      10      // WS (字时钟/L-R) 
// #define I2S_SCK_PIN     11      // SCK (位时钟)
// #define I2S_SD_PIN      12      // SD (数据输入)

// #define SAMPLE_RATE     16000  // 采样率 16kHz
// #define SAMPLE_BITS     32     // ICS-43434输出32位数据
// #define BUFFER_SIZE     512    // 缓冲区大小

// // 气流检测阈值
// #define AIRFLOW_THRESHOLD  1000000  // 根据实际情况调整

// int32_t samples[BUFFER_SIZE];

// void setup() {
//   Serial.begin(115200);
//   delay(1000);
//   Serial.println("\n=== ESP32-S3 ICS-43434 气流检测 ===");
  
//   // 初始化I2S
//   if (initI2S()) {
//     Serial.println("✓ I2S初始化成功");
//   } else {
//     Serial.println("✗ I2S初始化失败");
//     while(1);
//   }
  
//   Serial.println("开始检测气流...");
//   Serial.println("对着麦克风吹气测试！\n");
// }

// void loop() {
//   // 读取音频数据
//   size_t bytes_read = 0;
//   i2s_read(I2S_NUM_0, &samples, sizeof(samples), &bytes_read, portMAX_DELAY);
  
//   int samples_read = bytes_read / sizeof(int32_t);
  
//   // 计算平均幅度（能量）
//   long long sum = 0;
//   for (int i = 0; i < samples_read; i++) {
//     // 取绝对值累加
//     int32_t sample = samples[i];
//     sum += abs(sample);
//   }
  
//   long avgAmplitude = sum / samples_read;
  
//   // 检测气流
//   if (avgAmplitude > AIRFLOW_THRESHOLD) {
//     Serial.print("检测到气流! 强度: ");
//     Serial.println(avgAmplitude);
//   } else {
//     // 正常状态，显示当前音量
//     Serial.print("当前音量: ");
//     Serial.print(avgAmplitude);
//     Serial.println(" (安静)");
//   }
  
//   delay(100);  // 100ms检测一次
// }

// bool initI2S() {
//   // I2S配置
//   i2s_config_t i2s_config = {
//     .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),  // 接收模式
//     .sample_rate = SAMPLE_RATE,
//     .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
//     .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // ICS-43434单声道，左声道
//     .communication_format = I2S_COMM_FORMAT_STAND_I2S,
//     .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
//     .dma_buf_count = 4,
//     .dma_buf_len = 1024,
//     .use_apll = false,
//     .tx_desc_auto_clear = false,
//     .fixed_mclk = 0
//   };
  
//   // 引脚配置
//   i2s_pin_config_t pin_config = {
//     .bck_io_num = I2S_SCK_PIN,      // 位时钟
//     .ws_io_num = I2S_WS_PIN,        // 字时钟
//     .data_out_num = I2S_PIN_NO_CHANGE,  // 不使用输出
//     .data_in_num = I2S_SD_PIN       // 数据输入
//   };
  
//   // 安装I2S驱动
//   esp_err_t err = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
//   if (err != ESP_OK) {
//     Serial.printf("驱动安装失败: %d\n", err);
//     return false;
//   }
  
//   // 设置引脚
//   err = i2s_set_pin(I2S_NUM_0, &pin_config);
//   if (err != ESP_OK) {
//     Serial.printf("引脚设置失败: %d\n", err);
//     return false;
//   }
  
//   // 清空DMA缓冲
//   i2s_zero_dma_buffer(I2S_NUM_0);
  
//   return true;
// }



#include <driver/i2s.h>

// ICS-43434 引脚定义
#define I2S_WS_PIN      10  // LRCLK (Word Select)
#define I2S_SCK_PIN     11  // BCLK (Bit Clock)
#define I2S_SD_PIN      12  // DOUT (Serial Data)

// I2S 配置
#define I2S_PORT        I2S_NUM_0
#define SAMPLE_RATE     16000  // 采样率 16kHz
#define SAMPLE_BITS     32     // ICS-43434 输出 24 位，使用 32 位读取
#define DMA_BUF_COUNT   4
#define DMA_BUF_LEN     1024

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ICS-43434 Demo Starting...");
  
  // 配置 I2S
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // ICS-43434 单声道
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = DMA_BUF_COUNT,
    .dma_buf_len = DMA_BUF_LEN,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };
  
  // 配置引脚
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK_PIN,
    .ws_io_num = I2S_WS_PIN,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_SD_PIN
  };
  
  // 安装和配置 I2S 驱动
  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
  i2s_zero_dma_buffer(I2S_PORT);
  
  Serial.println("I2S initialized successfully!");
}

void loop() {
  // 读取 I2S 数据
  int32_t sample_buffer[128];
  size_t bytes_read = 0;
  
  i2s_read(I2S_PORT, &sample_buffer, sizeof(sample_buffer), &bytes_read, portMAX_DELAY);
  
  int samples_read = bytes_read / sizeof(int32_t);
  
  // 处理并输出数据
  for (int i = 0; i < samples_read; i++) {
    // ICS-43434 输出 24 位数据，存储在 32 位中的高 24 位
    int32_t sample = sample_buffer[i] >> 8;  // 右移 8 位获取 24 位数据
    
    // 方式1: 串口绘图仪格式（一行一个数值）
    Serial.println(sample);
    
    // 方式2: 同时打印原始数据（可选，注释掉以避免干扰绘图仪）
    // Serial.print("Sample: ");
    // Serial.print(sample);
    // Serial.print(" | dB: ");
    // Serial.println(20 * log10(abs(sample) / 8388608.0));  // 参考值
  }
  
  // 控制输出速率（可选）
  delay(100);
}