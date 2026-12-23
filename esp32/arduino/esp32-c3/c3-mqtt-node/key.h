#pragma once

#include <Arduino.h>

// 按键引脚定义
const uint8_t KEY_PIN = 2;          // 按键所接 GPIO

// 按键状态定义
#define KEY_PRESSED     0           // 按键按下状态
#define KEY_RELEASED    1           // 按键释放状态

// 消抖时间定义（单位：ms）
const uint16_t DEBOUNCE_TIME = 20;  // 消抖时间
const uint16_t LONG_PRESS_TIME = 1000;  // 长按时间阈值

// 按键状态结构体
struct KeyState {
    bool currentState;              // 当前状态
    bool lastState;                 // 上次状态
    bool debouncedState;           // 消抖后状态
    uint32_t lastDebounceTime;     // 上次消抖时间
    uint32_t pressStartTime;       // 按键开始按下时间
    bool isLongPress;              // 是否长按
};

// 函数声明
void key_init();                    // 按键初始化
void key_scan();                    // 按键扫描
bool key_is_pressed();              // 获取按键是否按下
bool key_is_released();             // 获取按键是否释放
bool key_is_clicked();              // 获取按键是否被点击（按下后释放）
bool key_is_long_pressed();         // 获取按键是否长按
void key_handle();                  // 按键处理函数
