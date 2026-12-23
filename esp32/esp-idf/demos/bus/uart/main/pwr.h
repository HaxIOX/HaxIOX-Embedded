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
#define LONG_MS        3000                


static TimerHandle_t s_long_tmr = NULL;
static volatile bool s_pressed = false;    
static volatile bool s_long_fired = false; 
void pwr_init(void);