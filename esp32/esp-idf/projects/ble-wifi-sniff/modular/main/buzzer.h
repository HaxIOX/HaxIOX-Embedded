#ifndef BUZZER_H
#define BUZZER_H

#include "common.h"

/**
 * @brief 初始化蜂鸣器GPIO
 */
void buzzer_init(void);

/**
 * @brief 开启蜂鸣器
 */
void buzzer_on(void);

/**
 * @brief 关闭蜂鸣器
 */
void buzzer_off(void);

/**
 * @brief 创建蜂鸣器控制任务
 */
void buzzer_control_task_create(void);
void buzzer_control_task(void *arg);
void buzzer_control_task_create(void);
void buzzer_control_task(void *arg);
#endif // BUZZER_H