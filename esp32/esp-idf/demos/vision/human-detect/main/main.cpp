#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// LCD和摄像头相关头文件
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_io.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_camera.h"

// BSP和人脸检测头文件
#include "esp32_s3_szp.h"
#include "who_human_face_detection.hpp"

static const char *TAG = "MAIN";

// 声明全局的LCD面板句柄，以便在其他文件中访问
esp_lcd_panel_handle_t panel_handle = NULL;

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Starting Human Face Detection Demo on 1.14 inch LCD");

    // 调用bsp层初始化函数，内部已处理IO控制
    // bsp_i2c_init();
    bsp_lcd_init();
    bsp_camera_init();
    
    // 启动AI人脸检测任务
    app_camera_ai_lcd();
}