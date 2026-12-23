// /*
//  * ESP32-S3 + PAM8302A 超简单音频输出
//  * 兼容 Arduino-ESP32 2.x 和 3.x 版本
//  */

// #define AUDIO_PIN  21   // 音频输出
// #define AMP_SD     8    // 功放使能
// #define PWM_FREQ   40000 // PWM 频率 40kHz

// void setup() {
//   Serial.begin(115200);
//   delay(1000);
//       pinMode(9, OUTPUT);
//   digitalWrite(9, HIGH);
//   Serial.println("\n=== ESP32 音频测试 ===\n");
  
//   // 1. 启用功放
//   pinMode(AMP_SD, OUTPUT);
//   digitalWrite(AMP_SD, LOW);
//   // Serial.println("✓ 功放已启用");
  
//   // 2. 配置 PWM (兼容新旧版本)
//   #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//     // Arduino 3.x 新 API
//     ledcAttach(AUDIO_PIN, PWM_FREQ, 8);  // 引脚, 频率, 分辨率
//     ledcWrite(AUDIO_PIN, 128);  // 静音中点
//   #else
//     // Arduino 2.x 旧 API
//     ledcSetup(0, PWM_FREQ, 8);
//     ledcAttachPin(AUDIO_PIN, 0);
//     ledcWrite(0, 128);
//   #endif
  
//   Serial.println("✓ PWM 已配置\n");
//   delay(1000);
  
//   // 3. 播放测试音
//   Serial.println("▶ 播放 440Hz (1秒)");
//   playFrequency(440, 1000);
//   delay(500);
  
//   Serial.println("▶ 播放 880Hz (1秒)");
//   playFrequency(880, 1000);
//   delay(500);
  
//   Serial.println("▶ 播放 1000Hz (1秒)");
//   playFrequency(1000, 1000);
//   delay(500);
  
//   Serial.println("\n✓ 测试完成");
//   Serial.println("\n如果没有声音:");
//   Serial.println("1. 检查 GPIO8 是否输出 3.3V");
//   Serial.println("2. 检查喇叭连接");
//   Serial.println("3. 用电池测试喇叭是否损坏\n");
// }

// void loop() {
//   // 播放音阶
//   Serial.println("▶ 播放音阶...");
  
//   int notes[] = {262, 294, 330, 349, 392, 440, 494, 523};
//   char* names[] = {"C", "D", "E", "F", "G", "A", "B", "C"};
  
//   for (int i = 0; i < 8; i++) {
//     Serial.printf("  %s: %d Hz\n", names[i], notes[i]);
//     playFrequency(notes[i], 300);
//     delay(100);
//   }
  
//   Serial.println();
//   delay(2000);
// }

// void playFrequency(int freq, int duration_ms) {
//   const int sampleRate = 8000;
//   const int samples = sampleRate * duration_ms / 1000;
  
//   for (int i = 0; i < samples; i++) {
//     float t = (float)i / sampleRate;
//     int duty = 128 + 100 * sin(2.0 * PI * freq * t);
    
//     // 限制范围
//     duty = constrain(duty, 20, 235);
    
//     // 输出 PWM (兼容新旧 API)
//     #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//       ledcWrite(AUDIO_PIN, duty);
//     #else
//       ledcWrite(0, duty);
//     #endif
    
//     delayMicroseconds(125);  // 8kHz 采样率
//   }
  
//   // 返回静音
//   #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//     ledcWrite(AUDIO_PIN, 128);
//   #else
//     ledcWrite(0, 128);
//   #endif
// }

// #include <Arduino.h>
// #include "voice_data.h"

// // GPIO 配置
// #define AUDIO_PIN  21
// #define AMP_SD     8    // ⚠️ LOW = 使能, HIGH = 关闭

// // 音频参数
// #define SAMPLE_RATE voice_sample_rate
// #define PWM_FREQ    40000  // 40kHz PWM
// #define AUDIO_GAIN  15     // 增益倍数 (可调: 10-30)

// const uint32_t us_per_sample = 1000000UL / SAMPLE_RATE;

// void setup() {
//       pinMode(9, OUTPUT);
//   digitalWrite(9, HIGH);
//   Serial.begin(115200);
//   delay(1000);
  
//   // Serial.println("\n=== ESP32 Voice Player ===");
//   // Serial.print("Sample rate: ");
//   // Serial.print(voice_sample_rate);
//   // Serial.println(" Hz");
//   // Serial.print("Samples: ");
//   // Serial.println(voice_length);
//   // Serial.print("Duration: ");
//   // Serial.print((float)voice_length / voice_sample_rate);
//   // Serial.println(" sec");
//   // Serial.print("Gain: ");
//   // Serial.println(AUDIO_GAIN);
  
//   // // 配置功放 (LOW = 使能)
//   // pinMode(AMP_SD, OUTPUT);
//   // digitalWrite(AMP_SD, HIGH);  // 初始关闭
//   // Serial.println("✓ Amp initialized (OFF)");
  
//   // // 配置 PWM
//   // #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//   //   ledcAttach(AUDIO_PIN, PWM_FREQ, 8);
//   //   ledcWrite(AUDIO_PIN, 128);
//   // #else
//   //   ledcSetup(0, PWM_FREQ, 8);
//   //   ledcAttachPin(AUDIO_PIN, 0);
//   //   ledcWrite(0, 128);
//   // #endif
//   // Serial.println("✓ PWM configured");
  
//   // delay(500);
  
//   // // 测试音
//   // Serial.println("\n▶ Test tone: 440 (2 sec)");
//   // digitalWrite(AMP_SD, LOW);  // 开启功放
//   // delay(10);
  
//   // playTestTone(440, 2000);
  
//   // digitalWrite(AMP_SD, HIGH); // 关闭功放
//   // Serial.println("✓ Test done!\n");
  
//   // delay(1000);
// }

// void loop() {
//   Serial.println(">>> Playing voice...");
  
//   // 开启功放 (LOW = 使能)
//   digitalWrite(AMP_SD, LOW);
//   delay(50);
  
//   uint32_t t_next = micros();
//   uint32_t next_mark = voice_sample_rate;
//   int16_t max_val = 0;
  
//   for (uint32_t i = 0; i < voice_length; i++) {
//     // 读取样本
//     int16_t sample = pgm_read_word_near(voice + i);
    
//     // 记录最大值
//     if (abs(sample) > abs(max_val)) max_val = sample;
    
//     // 应用增益
//     int32_t amplified = (int32_t)sample * AUDIO_GAIN;
    
//     // 限幅
//     if (amplified > 32767) amplified = 32767;
//     if (amplified < -32768) amplified = -32768;
    
//     // 转换为 PWM (0-255)
//     int duty = 128 + (amplified >> 8);
//     duty = constrain(duty, 0, 255);
    
//     // 输出 PWM
//     #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//       ledcWrite(AUDIO_PIN, duty);
//     #else
//       ledcWrite(0, duty);
//     #endif
    
//     // 精确定时
//     t_next += us_per_sample;
//     while ((int32_t)(t_next - micros()) > 0);
    
//     // 进度显示
//     if (i >= next_mark) {
//       Serial.print(next_mark / voice_sample_rate);
//       Serial.print(" sec (peak: ");
//       Serial.print(max_val);
//       Serial.println(")");
//       next_mark += voice_sample_rate;
//       max_val = 0;
//     }
//   }
  
//   // 关闭
//   #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//     ledcWrite(AUDIO_PIN, 128);
//   #else
//     ledcWrite(0, 128);
//   #endif
  
//   delay(10);
//   digitalWrite(AMP_SD, HIGH);  // 关闭功放
  
//   Serial.println(">>> Finished\n");
//   delay(3000);
// }

// void playTestTone(int freq, int duration_ms) {
//   const int sampleRate = 8000;
//   const int samples = sampleRate * duration_ms / 1000;
  
//   for (int i = 0; i < samples; i++) {
//     float t = (float)i / sampleRate;
//     int duty = 128 + 100 * sin(2.0 * PI * freq * t);
//     duty = constrain(duty, 20, 235);
    
//     #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//       ledcWrite(AUDIO_PIN, duty);
//     #else
//       ledcWrite(0, duty);
//     #endif
    
//     delayMicroseconds(125);
//   }
  
//   #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//     ledcWrite(AUDIO_PIN, 128);
//   #else
//     ledcWrite(0, 128);
//   #endif
// }

#include <Arduino.h>
#include <math.h>               // 新增：用于 expf、PI
#include "voice_data.h"

// GPIO 配置
#define AUDIO_PIN  21
#define AMP_SD     8    // ⚠️ LOW = 使能, HIGH = 关闭

// ====== 温升相关的最小改动开关 ======
#define PWM_FREQ    90000       // 原 40000 → 90000：减小超声无谓功
#define VOL         0.60f       // 全局音量（0.5~0.7 建议），替代大倍数增益
#define PEAK_LIMIT  0.80f       // 软限幅（防削顶）
#define FADE_MS     15          // 淡入/淡出时长（ms）
// ===================================

// 音频参数
#define SAMPLE_RATE voice_sample_rate
// #define PWM_FREQ    40000     // 原值，不再使用
// #define AUDIO_GAIN  15        // 原增益，不再使用（避免方波化导致发热）

const uint32_t us_per_sample = 1000000UL / SAMPLE_RATE;

void setup() {
  pinMode(9, OUTPUT);
  digitalWrite(9, HIGH);
  Serial.begin(115200);
  delay(1000);

  // 配置功放：上电先关闭（HIGH）
  pinMode(AMP_SD, OUTPUT);
  digitalWrite(AMP_SD, HIGH);

  // 配置 PWM：8bit，静音中点=50%占空（128）
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcAttach(AUDIO_PIN, PWM_FREQ, 8);
  ledcWrite(AUDIO_PIN, 128);
#else
  ledcSetup(0, PWM_FREQ, 8);
  ledcAttachPin(AUDIO_PIN, 0);
  ledcWrite(0, 128);
#endif

  delay(500);
}

void loop() {
  // 开启功放 (LOW = 使能)，并稍等稳定
  digitalWrite(AMP_SD, LOW);
  delay(10);

  uint32_t t_next = micros();
  uint32_t next_mark = voice_sample_rate;

  // —— 一阶高通去直流（fc≈20 Hz）——
  const float alpha = expf(-2.0f * PI * 20.0f / (float)SAMPLE_RATE);
  float y1 = 0.0f, x1 = 0.0f;

  // —— 淡入/淡出样本数 —— 
  const uint32_t fade_samp = (uint32_t)((FADE_MS / 1000.0f) * (float)SAMPLE_RATE);

  for (uint32_t i = 0; i < voice_length; i++) {
    // 读取样本（-32768..32767）并归一化到 -1..1
    int16_t sample = pgm_read_word_near(voice + i);
    float x = (float)sample / 32768.0f;

    // 高通去直流
    float y = alpha * (y1 + x - x1);
    y1 = y; x1 = x;

    // 软限幅（防削顶→防“白烧功率”）
    if (y >  PEAK_LIMIT) y =  PEAK_LIMIT;
    if (y < -PEAK_LIMIT) y = -PEAK_LIMIT;

    // 淡入/淡出窗
    float w = 1.0f;
    uint32_t remain = voice_length - i;
    if (i < fade_samp)            w = (float)i / (float)fade_samp;         // 淡入
    else if (remain < fade_samp)  w = (float)remain / (float)fade_samp;    // 淡出

    // 全局音量
    float z = y * VOL * w;

    // 映射到 8bit PWM 占空 (0..255)，中点=128
    int duty = (int)((z * 0.5f + 0.5f) * 255.0f);
    if (duty < 0) duty = 0; if (duty > 255) duty = 255;

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    ledcWrite(AUDIO_PIN, duty);
#else
    ledcWrite(0, duty);
#endif

    // 精确定时
    t_next += us_per_sample;
    while ((int32_t)(t_next - micros()) > 0) { /* busy-wait */ }

    // （可选）每秒打点
    // if (i >= next_mark) { next_mark += voice_sample_rate; }
  }

  // 回到静音中点（50% 占空），再关断功放
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcWrite(AUDIO_PIN, 128);
#else
  ledcWrite(0, 128);
#endif
  delay(10);
  digitalWrite(AMP_SD, HIGH);     // 关闭功放

  // 播完等 3 秒再播
  delay(3000);
}


//频率测试
// #include <Arduino.h>
// #include "voice_data.h"

// #define AUDIO_PIN  21
// #define AMP_SD     8
// #define PWM_FREQ   40000
// #define AUDIO_GAIN 15

// // 🔍 诊断模式: 测试不同采样率
// void setup() {
//       pinMode(9, OUTPUT);
//   digitalWrite(9, HIGH);
//   Serial.begin(115200);
//   delay(1000);
  
//   Serial.println("\n========================================");
//   Serial.println("    音频采样率诊断工具");
//   Serial.println("========================================\n");
  
//   Serial.print("头文件声明的采样率: ");
//   Serial.print(voice_sample_rate);
//   Serial.println(" Hz");
  
//   Serial.println("\n问题分析:");
//   Serial.println("  ✓ 有声音 = 硬件正常");
//   Serial.println("  ✗ 声音变粗/变慢 = 采样率太低");
//   Serial.println("  ✗ 声音变尖/变快 = 采样率太高\n");
  
//   // 配置硬件
//   pinMode(AMP_SD, OUTPUT);
//   digitalWrite(AMP_SD, HIGH);
  
//   #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//     ledcAttach(AUDIO_PIN, PWM_FREQ, 8);
//     ledcWrite(AUDIO_PIN, 128);
//   #else
//     ledcSetup(0, PWM_FREQ, 8);
//     ledcAttachPin(AUDIO_PIN, 0);
//     ledcWrite(0, 128);
//   #endif
  
//   delay(500);
  
//   Serial.println("========================================");
//   Serial.println("开始测试不同采样率");
//   Serial.println("========================================\n");
// }

// void loop() {
//   // 测试序列: 不同的采样率
//   int test_rates[] = {8000, 11025, 12000, 16000, 22050, 24000, 32000};
//   int num_tests = 7;
  
//   for (int i = 0; i < num_tests; i++) {
//     int test_rate = test_rates[i];
    
//     Serial.println("----------------------------------------");
//     Serial.print("▶ 测试采样率: ");
//     Serial.print(test_rate);
//     Serial.println(" Hz");
//     Serial.println("  听起来怎么样?");
//     Serial.println("  - 正常? → 这是正确的采样率!");
//     Serial.println("  - 太粗/慢? → 采样率应该更高");
//     Serial.println("  - 太尖/快? → 采样率应该更低");
//     Serial.println();
    
//     // 播放前 3 秒
//     playSample(test_rate, 0, test_rate * 3);
    
//     Serial.println("  (已播放 3 秒)\n");
//     delay(1000);
//   }
  
//   Serial.println("========================================");
//   Serial.println("测试完成!");
//   Serial.println("========================================");
//   Serial.println("\n请告诉我:");
//   Serial.println("1. 哪个采样率听起来最正常?");
//   Serial.println("2. 如果都不对,声音是太快还是太慢?\n");
  
//   Serial.println("等待 10 秒后重复测试...\n");
//   delay(10000);
// }

// void playSample(int sample_rate, uint32_t start, uint32_t count) {
//   const uint32_t us_per_sample = 1000000UL / sample_rate;
  
//   digitalWrite(AMP_SD, LOW);
//   delay(10);
  
//   uint32_t t_next = micros();
//   uint32_t end = (start + count < voice_length) ? (start + count) : voice_length;
  
//   for (uint32_t i = start; i < end; i++) {
//     int16_t sample = pgm_read_word_near(voice + i);
//     int32_t amplified = (int32_t)sample * AUDIO_GAIN;
    
//     if (amplified > 32767) amplified = 32767;
//     if (amplified < -32768) amplified = -32768;
    
//     int duty = 128 + (amplified >> 8);
//     duty = constrain(duty, 0, 255);
    
//     #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//       ledcWrite(AUDIO_PIN, duty);
//     #else
//       ledcWrite(0, duty);
//     #endif
    
//     t_next += us_per_sample;
//     while ((int32_t)(t_next - micros()) > 0);
//   }
  
//   #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
//     ledcWrite(AUDIO_PIN, 128);
//   #else
//     ledcWrite(0, 128);
//   #endif
  
//   delay(10);
//   digitalWrite(AMP_SD, HIGH);
// }