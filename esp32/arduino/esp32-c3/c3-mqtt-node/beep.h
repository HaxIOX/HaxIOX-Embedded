#pragma once

#include <Arduino.h>

// 蜂鸣器引脚定义
const uint8_t BEEP_PIN = 5;        // 蜂鸣器所接 GPIO

// 蜂鸣器工作模式定义
const uint16_t FAST_BEEP_DELAY = 100;    // 快响延时(ms)
const uint16_t SLOW_BEEP_DELAY = 500;    // 慢响延时(ms)
const uint8_t BEEP_COUNT = 3;            // 响铃次数

// 函数声明
void beep_init();                    // 蜂鸣器初始化
void beep_fast();                    // 快响模式
void beep_slow();                    // 慢响模式
void beep_long();                    // 长鸣模式
void beep_stop();                    // 停止蜂鸣