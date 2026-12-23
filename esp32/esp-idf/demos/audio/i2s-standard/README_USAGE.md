# ESP32 语音播放系统 - 使用说明

## 功能概述

- 从HTTP服务器下载PCM语音文件到Flash
- 通过I2S接口播放指定语音
- 支持多个语音文件管理和快速切换播放

---

## 核心接口

### 1. 播放指定语音

```c
esp_err_t play_voice(voice_id_t voice_id);
```

**参数**: `voice_id` - 语音文件ID枚举
**返回**: `ESP_OK`成功，其他失败

---

## 使用步骤

### 第一步：添加新语音文件

在 `i2s_std_example_main.c` 中找到语音枚举定义（约620行），添加新的语音ID：

```c
typedef enum {
    VOICE_CARD_CHECK = 0,           // 刷卡检测
    VOICE_DRUNK_DRIVING_WARNING,    // 酒驾警告  ← 新增
    VOICE_SUCCESS,                  // 成功提示
    // ... 根据需要继续添加
    VOICE_MAX
} voice_id_t;
```

### 第二步：更新文件路径映射

在语音文件路径映射表中（约630行）添加对应路径：

```c
static const char* voice_files[VOICE_MAX] = {
    "/spiffs/voice_card_check.pcm",
    "/spiffs/voice_drunk_driving_warning.pcm",  // ← 新增
    "/spiffs/voice_success.pcm",
    // ...
};
```

### 第三步：添加下载调用

在 `app_main()` 函数中（约904行）添加下载语句：

```c
void app_main(void)
{
    // ... 前面的初始化代码 ...

    // 下载语音文件（HTTP服务器地址按实际修改）
    download_pcm("http://192.168.71.111:8080/voice_card_check.pcm",
                 voice_files[VOICE_CARD_CHECK]);

    download_pcm("http://192.168.71.111:8080/voice_drunk_driving_warning.pcm",
                 voice_files[VOICE_DRUNK_DRIVING_WARNING]);

    // ... 其他文件 ...

    i2s_init();  // 初始化I2S
}
```

### 第四步：播放控制

在任意需要播放的位置调用：

```c
// 播放刷卡检测语音
play_voice(VOICE_CARD_CHECK);
vTaskDelay(pdMS_TO_TICKS(500));  // 两次播放间隔500ms

// 播放酒驾警告语音
play_voice(VOICE_DRUNK_DRIVING_WARNING);
```

---

## 配置说明

### WiFi配置（第601-602行）

```c
#define WIFI_SSID    "VIBTEK-2.4G"           // 修改为你的WiFi名称
#define WIFI_PASS    "vibrantech@1305-1"    // 修改为你的WiFi密码
```

### I2S引脚配置（第606-608行）

```c
#define I2S_BCLK     5   // 位时钟引脚
#define I2S_WS       18  // 字选择引脚（帧时钟）
#define I2S_DOUT     19  // 数据输出引脚
```

### PCM音频参数（第611行）

```c
#define SAMPLE_RATE  44100  // 采样率，需与PCM文件匹配
```

**注意**: 如果播放速度不对，调整此参数至PCM文件的实际采样率（如8000/16000/22050/44100）

---

## 常见问题

### Q1: 播放速度不对？
A: 修改 `SAMPLE_RATE` 至PCM文件的实际采样率

### Q2: 下载失败？
A: 检查WiFi连接、HTTP服务器地址和端口

### Q3: 播放无声？
A: 检查I2S引脚接线、功放供电、PCM文件格式

### Q4: Flash空间不足？
A: 查看分区表 `partitions.csv`，调整 `storage` 分区大小

---

## 完整调用示例

```c
// 刷卡检测场景
play_voice(VOICE_CARD_CHECK);
vTaskDelay(pdMS_TO_TICKS(1000));

// 根据检测结果播放
if (card_valid) {
    play_voice(VOICE_SUCCESS);
} else if (is_drunk_driving) {
    play_voice(VOICE_DRUNK_DRIVING_WARNING);
}
```

---

## 系统流程

```
启动 → NVS初始化 → Flash初始化 → WiFi连接 →
下载PCM文件 → I2S初始化 → 调用play_voice()播放
```

---

## 技术参数

- **音频格式**: PCM 16bit 立体声
- **I2S模式**: 标准模式（I2S_STD）
- **存储**: SPIFFS文件系统（Flash分区）
- **缓冲区**: 4KB
