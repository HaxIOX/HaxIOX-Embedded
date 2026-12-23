#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "beep.h"
#include "key.h"
#include "mqtt.h"

// 闹钟结构体
struct AlarmState {
    bool enabled;  // 闹钟使能状态
};

// 函数声明
void alarm_init();                          // 闹钟初始化
void alarm_set(bool enabled);               // 设置闹钟状态
void alarm_stop();                          // 停止闹钟
void alarm_handle_mqtt(const char* topic, const char* payload); // 处理MQTT消息
void alarm_handle_key();                    // 处理按键事件
void alarm_clear_settings();                // 清除设置
void alarm_ring();                          // 闹钟响铃处理
void alarm_setup();                         // 闹钟完整初始化（包括MQTT订阅等）
bool alarm_is_ringing();                    // 获取闹钟是否在响铃 