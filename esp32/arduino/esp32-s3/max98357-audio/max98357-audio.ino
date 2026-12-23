// #include <Arduino.h>
// #include <driver/i2s.h>
// #include "voice_data.h"

// // I2S 引脚配置
// #define I2S_BCLK  7
// #define I2S_LRC   8
// #define I2S_DOUT  9

// // I2S 端口
// #define I2S_NUM     I2S_NUM_0

// // 音频参数
// #define SAMPLE_RATE voice_sample_rate
// #define VOL         2.0f       // 音量控制 (0.0 - 1.0)

// void setupI2S() {
//   i2s_config_t i2s_config = {
//     .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
//     .sample_rate = SAMPLE_RATE,
//     .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
//     .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // 单声道
//     .communication_format = I2S_COMM_FORMAT_STAND_I2S,
//     .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
//     .dma_buf_count = 8,
//     .dma_buf_len = 256,
//     .use_apll = false,
//     .tx_desc_auto_clear = true,
//     .fixed_mclk = 0
//   };

//   i2s_pin_config_t pin_config = {
//     .bck_io_num = I2S_BCLK,
//     .ws_io_num = I2S_LRC,
//     .data_out_num = I2S_DOUT,
//     .data_in_num = I2S_PIN_NO_CHANGE
//   };

//   // 安装和配置I2S驱动
//   i2s_driver_install(I2S_NUM, &i2s_config, 0, NULL);
//   i2s_set_pin(I2S_NUM, &pin_config);
//   i2s_zero_dma_buffer(I2S_NUM);
// }

// void setup() {
//   Serial.begin(115200);
//   delay(1000);
//   Serial.println("MAX98357A I2S Audio Demo");

//   // 初始化I2S
//   setupI2S();
  
//   Serial.printf("Sample Rate: %d Hz\n", SAMPLE_RATE);
//   Serial.printf("Length: %d samples\n", voice_length);
//   Serial.println("Ready to play...");
// }

// void loop() {
//   Serial.println("开始播放...");
  
//   // 播放音频数据
//   size_t bytes_written;
//   const size_t chunk_size = 256;  // 每次发送256个样本
//   int16_t buffer[chunk_size];
  
//   for (uint32_t i = 0; i < voice_length; i += chunk_size) {
//     // 计算本次发送的样本数
//     size_t samples_to_send = chunk_size;
//     if (i + chunk_size > voice_length) {
//       samples_to_send = voice_length - i;
//     }
    
//     // 从PROGMEM读取数据并应用音量
//     for (size_t j = 0; j < samples_to_send; j++) {
//       int16_t sample = pgm_read_word_near(voice + i + j);
//       // 应用音量控制
//       buffer[j] = (int16_t)(sample * VOL);
//     }
    
//     // 通过I2S发送
//     i2s_write(I2S_NUM, buffer, samples_to_send * sizeof(int16_t), 
//               &bytes_written, portMAX_DELAY);
//   }
  
//   Serial.println("播放完成");
  
//   delay(3000);
// }

// 


#include <Arduino.h>
#include <driver/i2s.h>
#include "voice_data.h"

// I2S 引脚配置
#define I2S_BCLK  27
#define I2S_LRC   14
#define I2S_DOUT  26

#define AMP_SD_PIN 25   // SD_MODE#
#define MAIN_POWER_PIN 13

// I2S 端口
#define I2S_PORT   I2S_NUM_0

// 音频参数
#define SAMPLE_RATE voice_sample_rate
#define VOL         8.0f     // 先别 12，确认有声再慢慢加

void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,  // ★ 立体声，左右都送
    .communication_format = (i2s_comm_format_t)(I2S_COMM_FORMAT_I2S | I2S_COMM_FORMAT_I2S_MSB),
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num   = I2S_BCLK,
    .ws_io_num    = I2S_LRC,
    .data_out_num = I2S_DOUT,
    .data_in_num  = I2S_PIN_NO_CHANGE
  };

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
  i2s_zero_dma_buffer(I2S_PORT);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  // 整机电源：按你板子的逻辑拉低
  pinMode(MAIN_POWER_PIN, OUTPUT);
  digitalWrite(MAIN_POWER_PIN, HIGH);    // ★ 和 demo 一致

  // 使能功放 SD_MODE#
  pinMode(AMP_SD_PIN, OUTPUT);
  digitalWrite(AMP_SD_PIN, HIGH);

  Serial.println("MAX98357A I2S Voice Demo");

  setupI2S();

  Serial.printf("Sample Rate: %u Hz\n", SAMPLE_RATE);
  Serial.printf("Length: %u samples\n", voice_length);
  Serial.println("Ready to play...");
}

void loop() {
  Serial.println("开始播放...");

  size_t bytes_written;
  const size_t chunk_size = 256;              // 每次 256 个“单声道”样本
  int16_t buffer[chunk_size * 2];            // ★ *2：左右声道

  for (uint32_t i = 0; i < voice_length; i += chunk_size) {
    size_t samples_to_send = chunk_size;
    if (i + chunk_size > voice_length) {
      samples_to_send = voice_length - i;
    }

    for (size_t j = 0; j < samples_to_send; j++) {
      // 从 PROGMEM 读 int16_t
      int16_t sample = pgm_read_word_near(voice + i + j);

      // 放大 + 饱和
      float scaled = sample * VOL;
      if (scaled > 32767.0f)  scaled = 32767.0f;
      if (scaled < -32768.0f) scaled = -32768.0f;
      int16_t out = (int16_t)scaled;

      // ★ 左右声道都写
      buffer[2 * j]     = out;  // Left
      buffer[2 * j + 1] = out;  // Right
    }

    // ★ 注意：写入的是 samples_to_send * 2 个 16bit
    i2s_write(I2S_PORT,
              buffer,
              samples_to_send * 2 * sizeof(int16_t),
              &bytes_written,
              portMAX_DELAY);
  }

  Serial.println("播放完成");
  delay(3000);
}