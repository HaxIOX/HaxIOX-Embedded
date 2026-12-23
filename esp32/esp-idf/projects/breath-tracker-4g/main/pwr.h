#pragma once

#include "esp_log.h"
#include "driver/gpio.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gptimer.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#define   pwr_pin    GPIO_NUM_10
#define   bat_control GPIO_NUM_9
#define   key_up GPIO_NUM_38
#define   motor_pin GPIO_NUM_6
#define LONG_MS        3000                




void motor_on(void);
void motor_off(void);
void motor_init(void);
void pwr_and_key_init(void);
// pwr.h
void start_heating_vibration(void);
bool is_heating_vibration_running(void);
esp_err_t notify_start_heating_vibration(void); 
void stop_heating_vibration(void);
