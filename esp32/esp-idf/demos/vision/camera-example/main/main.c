/**
 * This example takes a picture every 5s and print its size on serial monitor.
 */

// =============================== SETUP ======================================

// 1. Board setup (Uncomment):
// #define BOARD_WROVER_KIT
// #define BOARD_ESP32CAM_AITHINKER
// #define BOARD_ESP32S3_WROOM
// #define BOARD_ESP32S3_GOOUUU

/**
 * 2. Kconfig setup
 *
 * If you have a Kconfig file, copy the content from
 *  https://github.com/espressif/esp32-camera/blob/master/Kconfig into it.
 * In case you haven't, copy and paste this Kconfig file inside the src directory.
 * This Kconfig file has definitions that allows more control over the camera and
 * how it will be initialized.
 */

/**
 * 3. Enable PSRAM on sdkconfig:
 *
 * CONFIG_ESP32_SPIRAM_SUPPORT=y
 *
 * More info on
 * https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/kconfig.html#config-esp32-spiram-support
 */

// ================================ CODE ======================================

// #include <esp_log.h>
// #include <esp_system.h>
// #include <nvs_flash.h>
// #include <sys/param.h>
// #include <string.h>

// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"

// // support IDF 5.x
// #ifndef portTICK_RATE_MS
// #define portTICK_RATE_MS portTICK_PERIOD_MS
// #endif

// #include "esp_camera.h"

// // #define BOARD_ESP32S3_WROOM 1

// // // ESP32S3 (WROOM) PIN Map
// // #ifdef BOARD_ESP32S3_WROOM
// #define CAM_PIN_PWDN 5  // 38
// #define CAM_PIN_RESET 4 // software reset will be performed
// #define CAM_PIN_VSYNC 6
// #define CAM_PIN_HREF 7

// #define CAM_PIN_PCLK 8  // 13
// #define CAM_PIN_XCLK -1 // 15
// #define CAM_PIN_SIOD 2  // 4
// #define CAM_PIN_SIOC 1  // 5

// #define CAM_PIN_D0 15 // 11
// #define CAM_PIN_D1 16 // 9
// #define CAM_PIN_D2 13 // 8
// #define CAM_PIN_D3 14 // 10
// #define CAM_PIN_D4 12 // 12
// #define CAM_PIN_D5 11 // 18
// #define CAM_PIN_D6 10 // 17
// #define CAM_PIN_D7 9  // 16

// #define EXAMPLE_PIN_NUM_DATA0 11   // MOSI
// #define EXAMPLE_PIN_NUM_PCLK 12    // SCLK
// #define EXAMPLE_PIN_NUM_CS 10      // CS
// #define EXAMPLE_PIN_NUM_DC 8       // DC
// #define EXAMPLE_PIN_NUM_RST 9      // RST
// #define EXAMPLE_PIN_NUM_BK_LIGHT 7 // 背光

// #define EXAMPLE_LCD_H_RES 135 // 确保这里是 240
// #define EXAMPLE_LCD_V_RES 240 // 确保这里是 135

// static const char *TAG = "example:take_picture";

// #if ESP_CAMERA_SUPPORTED
// static camera_config_t camera_config = {
//     .pin_pwdn = CAM_PIN_PWDN,
//     .pin_reset = CAM_PIN_RESET,
//     .pin_xclk = CAM_PIN_XCLK,
//     .pin_sccb_sda = CAM_PIN_SIOD,
//     .pin_sccb_scl = CAM_PIN_SIOC,

//     .pin_d7 = CAM_PIN_D7,
//     .pin_d6 = CAM_PIN_D6,
//     .pin_d5 = CAM_PIN_D5,
//     .pin_d4 = CAM_PIN_D4,
//     .pin_d3 = CAM_PIN_D3,
//     .pin_d2 = CAM_PIN_D2,
//     .pin_d1 = CAM_PIN_D1,
//     .pin_d0 = CAM_PIN_D0,
//     .pin_vsync = CAM_PIN_VSYNC,
//     .pin_href = CAM_PIN_HREF,
//     .pin_pclk = CAM_PIN_PCLK,

//     // XCLK 20MHz or 10MHz for OV2640 double FPS (Experimental)
//     .xclk_freq_hz = 10000000,//20000000,
//     .ledc_timer = LEDC_TIMER_0,
//     .ledc_channel = LEDC_CHANNEL_0,

//     .pixel_format = PIXFORMAT_JPEG, // PIXFORMAT_RGB565, //YUV422,GRAYSCALE,RGB565,JPEG
//     .frame_size = FRAMESIZE_QQVGA,  // FRAMESIZE_QVGA,    //QQVGA-UXGA, For ESP32, do not use sizes above QVGA when not JPEG. The performance of the ESP32-S series has improved a lot, but JPEG mode always gives better frame rates.

//     .jpeg_quality = 12, // 0-63, for OV series camera sensors, lower number means higher quality
//     .fb_count = 1,      // When jpeg mode is used, if fb_count more than one, the driver will work in continuous mode.
//     .fb_location = CAMERA_FB_IN_PSRAM,
//     .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
// };

// static esp_err_t init_camera(void)
// {
//     // initialize the camera
//     esp_err_t err = esp_camera_init(&camera_config);
//     if (err != ESP_OK)
//     {
//         ESP_LOGE(TAG, "Camera Init Failed");
//         return err;
//     }

//     return ESP_OK;
// }
// #endif

// void app_main(void)
// {
// #if ESP_CAMERA_SUPPORTED
//     if (ESP_OK != init_camera())
//     {
//         return;
//     }

//     while (1)
//     {
//         ESP_LOGI(TAG, "Taking picture...");
//         camera_fb_t *pic = esp_camera_fb_get();

//         if (!pic)
//         { // 或者 if (pic == NULL)
//             ESP_LOGE(TAG, "获取图像失败! 请检查DVP接线或摄像头电源。");
//             // 这里可以选择延时后重试，或者重启
//             vTaskDelay(1000 / portTICK_PERIOD_MS);
//             continue; // 跳过本次循环，尝试下一次
//         }

//         // use pic->buf to access the image
//         ESP_LOGI(TAG, "Picture taken! Its size was: %zu bytes", pic->len);
//         esp_camera_fb_return(pic);

//         vTaskDelay(5000 / portTICK_RATE_MS);
//     }
// #else
//     ESP_LOGE(TAG, "Camera support is not available for this chip");
//     return;
// #endif
// }

// 包含LCD和摄像头的头文件
// #include "esp_lcd_panel_ops.h"
// #include "esp_lcd_panel_vendor.h"
// #include "driver/spi_master.h"
// #include "esp_camera.h"
// #include "sdkconfig.h"
// #include "esp_lcd_panel_io.h"
// #include "esp_heap_caps.h"
// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/gpio.h"

// // 包含LCD和摄像头的头文件
// #include "esp_lcd_panel_ops.h"
// #include "esp_lcd_panel_rgb.h"
// #include "esp_lcd_panel_vendor.h"
// #include "driver/spi_master.h"
// #include "esp_camera.h"

// // ---------------------- CAMERA 引脚定义 ------------------------
// // !! 您必须根据您的硬件接线修改这些引脚定义 (此处以AI-Thinker ESP32-CAM模组为例) !!
// // // ESP32S3 (WROOM) PIN Map

// #define CAM_PIN_PWDN 5  // 38
// #define CAM_PIN_RESET 4 // software reset will be performed
// #define CAM_PIN_VSYNC 6
// #define CAM_PIN_HREF 7

// #define CAM_PIN_PCLK 8  // 13
// #define CAM_PIN_XCLK -1 // 15
// #define CAM_PIN_SIOD 2  // 4
// #define CAM_PIN_SIOC 1  // 5

// #define CAM_PIN_D0 15 // 11
// #define CAM_PIN_D1 16 // 9
// #define CAM_PIN_D2 13 // 8
// #define CAM_PIN_D3 14 // 10
// #define CAM_PIN_D4 12 // 12
// #define CAM_PIN_D5 11 // 18
// #define CAM_PIN_D6 10 // 17
// #define CAM_PIN_D7 9  // 16
// static const char *TAG = "CAMERA_TO_LCD";

// // ======================= 硬件配置区 ============================
// // --- 1. 选择你的开发板 ---
// // #define BOARD_ESP32S3_WROOM

// // --- 2. LCD 引脚定义 ---
// // 警告：请确保这里的引脚没有和下面的摄像头引脚冲突！
// #define LCD_HOST SPI2_HOST
// #define LCD_PIXEL_CLOCK_HZ (40 * 1000 * 1000)
// #define LCD_PIN_NUM_SCLK 39
// #define LCD_PIN_NUM_MOSI 40
// #define LCD_PIN_NUM_RST 41
// #define LCD_PIN_NUM_DC 42
// #define LCD_PIN_NUM_CS 45
// #define LCD_PIN_NUM_BK_LIGHT 47

// // --- 3. 屏幕分辨率 ---
// #define LCD_H_RES 135
// #define LCD_V_RES 240
// #define LCD_BK_LIGHT_ON_LEVEL 1

// // --- 4. CAMERA 引脚定义 ---
// // #ifdef BOARD_ESP32S3_WROOM
// // 警告：以下是一组示例引脚，您必须根据您的硬件连接修改，
// // 并且确保它们不与上面的LCD引脚冲突！
// // #define CAM_PIN_PWDN -1 // Power Down引脚，不使用则设为-1
// // #define CAM_PIN_RESET 4 // Reset引脚
// // #define CAM_PIN_XCLK 15 // XCLK引脚
// // #define CAM_PIN_SIOD 2  // SCCB (I2C) SDA
// // #define CAM_PIN_SIOC 1  // SCCB (I2C) SCL

// // #define CAM_PIN_D7 16   // DVP Data 7
// // #define CAM_PIN_D6 17   // DVP Data 6
// // #define CAM_PIN_D5 18   // DVP Data 5
// // #define CAM_PIN_D4 14   // DVP Data 4
// // #define CAM_PIN_D3 13   // DVP Data 3
// // #define CAM_PIN_D2 5    // DVP Data 2
// // #define CAM_PIN_D1 3    // DVP Data 1
// // #define CAM_PIN_D0 19   // DVP Data 0
// // #define CAM_PIN_VSYNC 6 // VSYNC
// // #define CAM_PIN_HREF 21 // HREF
// // #define CAM_PIN_PCLK 20 // PCLK
// // #endif
// // ===================== 硬件配置区结束 ==========================

// // 全局变量
// static esp_lcd_panel_handle_t panel_handle = NULL;

// static esp_err_t init_camera(void)
// {
//     camera_config_t camera_config = {
//         .pin_pwdn = CAM_PIN_PWDN,
//         .pin_reset = CAM_PIN_RESET,
//         .pin_xclk = CAM_PIN_XCLK,
//         .pin_sccb_sda = CAM_PIN_SIOD,
//         .pin_sccb_scl = CAM_PIN_SIOC,

//         .pin_d7 = CAM_PIN_D7,
//         .pin_d6 = CAM_PIN_D6,
//         .pin_d5 = CAM_PIN_D5,
//         .pin_d4 = CAM_PIN_D4,
//         .pin_d3 = CAM_PIN_D3,
//         .pin_d2 = CAM_PIN_D2,
//         .pin_d1 = CAM_PIN_D1,
//         .pin_d0 = CAM_PIN_D0,
//         .pin_vsync = CAM_PIN_VSYNC,
//         .pin_href = CAM_PIN_HREF,
//         .pin_pclk = CAM_PIN_PCLK,

//         .xclk_freq_hz = 20000000,
//         .ledc_timer = LEDC_TIMER_0,
//         .ledc_channel = LEDC_CHANNEL_0,

//         .pixel_format = PIXFORMAT_JPEG,
//         .frame_size = FRAMESIZE_QQVGA,

//         .jpeg_quality = 12,
//         .fb_count = 1,
//         .fb_location = CAMERA_FB_IN_PSRAM,
//         .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
//     };

//     // .pin_pwdn = CAM_PIN_PWDN,
//     // .pin_reset = CAM_PIN_RESET,
//     // .pin_xclk = CAM_PIN_XCLK,
//     // .pin_sccb_sda = CAM_PIN_SIOD,
//     // .pin_sccb_scl = CAM_PIN_SIOC,

//     // .pin_d7 = CAM_PIN_D7,
//     // .pin_d6 = CAM_PIN_D6,
//     // .pin_d5 = CAM_PIN_D5,
//     // .pin_d4 = CAM_PIN_D4,
//     // .pin_d3 = CAM_PIN_D3,
//     // .pin_d2 = CAM_PIN_D2,
//     // .pin_d1 = CAM_PIN_D1,
//     // .pin_d0 = CAM_PIN_D0,
//     // .pin_vsync = CAM_PIN_VSYNC,
//     // .pin_href = CAM_PIN_HREF,
//     // .pin_pclk = CAM_PIN_PCLK,

//     // // XCLK 20MHz or 10MHz for OV2640 double FPS (Experimental)
//     // .xclk_freq_hz = 20000000,
//     // .ledc_timer = LEDC_TIMER_0,
//     // .ledc_channel = LEDC_CHANNEL_0,

//     // .pixel_format = PIXFORMAT_JPEG, // PIXFORMAT_RGB565, //YUV422,GRAYSCALE,RGB565,JPEG
//     // .frame_size = FRAMESIZE_QQVGA,  // FRAMESIZE_QVGA,    //QQVGA-UXGA, For ESP32, do not use sizes above QVGA when not JPEG. The performance of the ESP32-S series has improved a lot, but JPEG mode always gives better frame rates.

//     // .jpeg_quality = 12, // 0-63, for OV series camera sensors, lower number means higher quality
//     // .fb_count = 1,      // When jpeg mode is used, if fb_count more than one, the driver will work in continuous mode.
//     // .fb_location = CAMERA_FB_IN_PSRAM,
//     // .grab_mode = CAMERA_GRAB_WHEN_EMPTY,


//     esp_err_t err = esp_camera_init(&camera_config);
//     if (err != ESP_OK)
//     {
//         ESP_LOGE(TAG, "Camera Init Failed: %s", esp_err_to_name(err));
//         return err;
//     }
//     ESP_LOGI(TAG, "Camera Init OK");
//     return ESP_OK;
// }

// static esp_err_t init_lcd(void)
// {
//     // 初始化背光引脚
//     gpio_set_direction(LCD_PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);

//     // 初始化SPI总线
//     spi_bus_config_t buscfg = {
//         .sclk_io_num = LCD_PIN_NUM_SCLK,
//         .mosi_io_num = LCD_PIN_NUM_MOSI,
//         .miso_io_num = -1,
//         .quadwp_io_num = -1,
//         .quadhd_io_num = -1,
//         .max_transfer_sz = LCD_H_RES * LCD_V_RES * 2,
//     };
//     ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

//     esp_lcd_panel_io_handle_t io_handle = NULL;

//     // 修复：使用正确的esp_lcd_panel_io_spi_config_t结构体
//     esp_lcd_panel_io_spi_config_t io_config = {
//         .dc_gpio_num = LCD_PIN_NUM_DC,
//         .cs_gpio_num = LCD_PIN_NUM_CS,
//         .pclk_hz = LCD_PIXEL_CLOCK_HZ,
//         .lcd_cmd_bits = 8,
//         .lcd_param_bits = 8,
//         .spi_mode = 0,
//         .trans_queue_depth = 10,
//         .on_color_trans_done = NULL,
//         .user_ctx = NULL,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

//     // 修复：使用正确的esp_lcd_panel_dev_config_t结构体
//     esp_lcd_panel_dev_config_t panel_config = {
//         .reset_gpio_num = LCD_PIN_NUM_RST,
//         .rgb_endian = LCD_RGB_ENDIAN_RGB,
//         .bits_per_pixel = 16,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));

//     // LCD初始化序列
//     esp_lcd_panel_reset(panel_handle);
//     esp_lcd_panel_init(panel_handle);
//     esp_lcd_panel_invert_color(panel_handle, true);
//     esp_lcd_panel_swap_xy(panel_handle, true);
//     esp_lcd_panel_mirror(panel_handle, true, false);

//     // 为135x240屏幕设置偏移，可能需要根据具体屏幕调整
//     esp_lcd_panel_set_gap(panel_handle, 40, 52);

//     esp_lcd_panel_disp_on_off(panel_handle, true);

//     // 打开背光
//     gpio_set_level(LCD_PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL);

//     ESP_LOGI(TAG, "LCD Init OK");
//     return ESP_OK;
// }

// void camera_display_task(void *pvParameters)
// {
//     while (1)
//     {
//         camera_fb_t *fb = esp_camera_fb_get();
//         if (!fb)
//         {
//             ESP_LOGE(TAG, "Camera capture failed");
//             vTaskDelay(pdMS_TO_TICKS(1000));
//             continue;
//         }

//         // 显示图像到LCD
//         esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, fb->width, fb->height, (uint16_t *)fb->buf);

//         // 释放帧缓冲区
//         esp_camera_fb_return(fb);

//         // 短暂延时，控制帧率
//         vTaskDelay(pdMS_TO_TICKS(10));
//     }
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "Starting Camera-LCD Demo");

//     // 初始化LCD和摄像头
//     ESP_ERROR_CHECK(init_lcd());
//     ESP_ERROR_CHECK(init_camera());

//     // 创建摄像头显示任务
//     xTaskCreate(camera_display_task, "cam_disp_task", 4096, NULL, 5, NULL);

//     ESP_LOGI(TAG, "Camera-LCD Demo Started");
// }
//摄像头有反应
// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/gpio.h"
// #include "sdkconfig.h"

// // LCD相关头文件
// #include "esp_lcd_panel_ops.h"
// #include "esp_lcd_panel_vendor.h"
// #include "esp_lcd_panel_io.h"
// #include "driver/spi_master.h"
// #include "esp_heap_caps.h"

// // 摄像头相关头文件
// #include "esp_camera.h"

// static const char *TAG = "CAMERA_TO_LCD";

// // ======================= 硬件配置区 ============================
// // --- 1. LCD 引脚定义 ---
// #define LCD_HOST            SPI2_HOST
// #define LCD_PIXEL_CLOCK_HZ  (40 * 1000 * 1000)
// #define LCD_PIN_NUM_SCLK    39
// #define LCD_PIN_NUM_MOSI    40
// #define LCD_PIN_NUM_RST     41
// #define LCD_PIN_NUM_DC      42
// #define LCD_PIN_NUM_CS      45
// #define LCD_PIN_NUM_BK_LIGHT 47

// // --- 2. 屏幕分辨率 ---
// #define LCD_H_RES           135
// #define LCD_V_RES           240
// #define LCD_BK_LIGHT_ON_LEVEL  1

// // --- 3. CAMERA 引脚定义 (根据您提供的引脚映射) ---
// #define CAM_PIN_PWDN    5   // Power Down引脚
// #define CAM_PIN_RESET   4   // Reset引脚  
// #define CAM_PIN_XCLK    3   // XCLK引脚 - 重要：不能为-1！
// #define CAM_PIN_SIOD    2   // SCCB (I2C) SDA
// #define CAM_PIN_SIOC    1   // SCCB (I2C) SCL

// #define CAM_PIN_D7      9   // DVP Data 7
// #define CAM_PIN_D6      10  // DVP Data 6  
// #define CAM_PIN_D5      11  // DVP Data 5
// #define CAM_PIN_D4      12  // DVP Data 4
// #define CAM_PIN_D3      14  // DVP Data 3
// #define CAM_PIN_D2      13  // DVP Data 2
// #define CAM_PIN_D1      16  // DVP Data 1
// #define CAM_PIN_D0      15  // DVP Data 0
// #define CAM_PIN_VSYNC   6   // VSYNC
// #define CAM_PIN_HREF    7   // HREF
// #define CAM_PIN_PCLK    8   // PCLK
// // ===================== 硬件配置区结束 ==========================

// // 全局变量
// static esp_lcd_panel_handle_t panel_handle = NULL;

// static esp_err_t init_camera(void)
// {
//     // 摄像头配置结构体
//     camera_config_t camera_config = {
//         .pin_pwdn = CAM_PIN_PWDN,
//         .pin_reset = CAM_PIN_RESET,
//         .pin_xclk = CAM_PIN_XCLK,
//         .pin_sccb_sda = CAM_PIN_SIOD,
//         .pin_sccb_scl = CAM_PIN_SIOC,

//         .pin_d7 = CAM_PIN_D7,
//         .pin_d6 = CAM_PIN_D6,
//         .pin_d5 = CAM_PIN_D5,
//         .pin_d4 = CAM_PIN_D4,
//         .pin_d3 = CAM_PIN_D3,
//         .pin_d2 = CAM_PIN_D2,
//         .pin_d1 = CAM_PIN_D1,
//         .pin_d0 = CAM_PIN_D0,
//         .pin_vsync = CAM_PIN_VSYNC,
//         .pin_href = CAM_PIN_HREF,
//         .pin_pclk = CAM_PIN_PCLK,

//         // 降低XCLK频率以减少数据产生速度
//         .xclk_freq_hz = 8000000,   // 从10MHz降到8MHz
//         .ledc_timer = LEDC_TIMER_0,
//         .ledc_channel = LEDC_CHANNEL_0,

//         // 像素格式和帧大小 - 使用更小的分辨率
//         .pixel_format = PIXFORMAT_RGB565,
//         .frame_size = FRAMESIZE_QQVGA,    // 160x120，最小分辨率
        
//         // 帧缓冲配置 - 关键优化
//         .jpeg_quality = 12,
//         .fb_count = 2,                    // 增加到2个帧缓冲，减少溢出
//         .fb_location = CAMERA_FB_IN_PSRAM,
//         .grab_mode = CAMERA_GRAB_LATEST,  // 改为获取最新帧，丢弃旧帧
//     };

//     ESP_LOGI(TAG, "Initializing camera with XCLK=%d, pins: D0=%d, D7=%d, PCLK=%d, VSYNC=%d", 
//              CAM_PIN_XCLK, CAM_PIN_D0, CAM_PIN_D7, CAM_PIN_PCLK, CAM_PIN_VSYNC);

//     esp_err_t err = esp_camera_init(&camera_config);
//     if (err != ESP_OK) {
//         ESP_LOGE(TAG, "Camera Init Failed: %s", esp_err_to_name(err));
//         ESP_LOGE(TAG, "请检查以下几点:");
//         ESP_LOGE(TAG, "1. 摄像头模块是否正确连接");
//         ESP_LOGE(TAG, "2. 引脚定义是否与硬件一致");
//         ESP_LOGE(TAG, "3. 摄像头电源是否正常");
//         ESP_LOGE(TAG, "4. I2C引脚(SDA=%d, SCL=%d)是否正确", CAM_PIN_SIOD, CAM_PIN_SIOC);
//         return err;
//     }
    
//     ESP_LOGI(TAG, "Camera Init OK");
    
//     // 获取摄像头传感器信息
//     sensor_t *s = esp_camera_sensor_get();
//     if (s) {
//         ESP_LOGI(TAG, "Camera sensor detected: ID=0x%02X", s->id.PID);
        
//         // OV5640特定优化
//         if (s->id.PID == OV5640_PID) {
//             ESP_LOGI(TAG, "Applying OV5640 specific optimizations");
            
//             // 降低帧率以减少数据量
//             s->set_framesize(s, FRAMESIZE_QQVGA);
//             s->set_quality(s, 12);
            
//             // 设置较低的帧率
//             s->set_reg(s, 0x3035, 0x00, 0x21);  // 降低帧率寄存器
            
//             // 等待设置生效
//             vTaskDelay(pdMS_TO_TICKS(100));
//         }
//     }
    
//     return ESP_OK;
// }

// static esp_err_t init_lcd(void)
// {
//     // 初始化背光引脚
//     gpio_set_direction(LCD_PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);

//     // 初始化SPI总线
//     spi_bus_config_t buscfg = {
//         .sclk_io_num = LCD_PIN_NUM_SCLK,
//         .mosi_io_num = LCD_PIN_NUM_MOSI,
//         .miso_io_num = -1,
//         .quadwp_io_num = -1,
//         .quadhd_io_num = -1,
//         .max_transfer_sz = LCD_H_RES * LCD_V_RES * 2,
//     };
//     ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

//     esp_lcd_panel_io_handle_t io_handle = NULL;
    
//     // 修复：使用正确的esp_lcd_panel_io_spi_config_t结构体
//     esp_lcd_panel_io_spi_config_t io_config = {
//         .dc_gpio_num = LCD_PIN_NUM_DC,
//         .cs_gpio_num = LCD_PIN_NUM_CS,
//         .pclk_hz = LCD_PIXEL_CLOCK_HZ,
//         .lcd_cmd_bits = 8,
//         .lcd_param_bits = 8,
//         .spi_mode = 0,
//         .trans_queue_depth = 10,
//         .on_color_trans_done = NULL,
//         .user_ctx = NULL,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

//     // 修复：使用正确的esp_lcd_panel_dev_config_t结构体
//     esp_lcd_panel_dev_config_t panel_config = {
//         .reset_gpio_num = LCD_PIN_NUM_RST,
//         .rgb_endian = LCD_RGB_ENDIAN_RGB,
//         .bits_per_pixel = 16,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));
    
//     // LCD初始化序列
//     esp_lcd_panel_reset(panel_handle);
//     esp_lcd_panel_init(panel_handle);
//     esp_lcd_panel_invert_color(panel_handle, true);
//     esp_lcd_panel_swap_xy(panel_handle, true);
//     esp_lcd_panel_mirror(panel_handle, true, false);
    
//     // 为135x240屏幕设置偏移，可能需要根据具体屏幕调整
//     esp_lcd_panel_set_gap(panel_handle, 52, 40);
    
//     esp_lcd_panel_disp_on_off(panel_handle, true);

//     // 打开背光
//     gpio_set_level(LCD_PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL);
    
//     ESP_LOGI(TAG, "LCD Init OK");
//     return ESP_OK;
// }

// void camera_display_task(void *pvParameters)
// {
//     TickType_t last_frame_time = 0;
//     uint32_t frame_count = 0;
//     uint32_t overflow_count = 0;
    
//     ESP_LOGI(TAG, "Camera display task started");
    
//     while (1) {
//         TickType_t start_time = xTaskGetTickCount();
        
//         camera_fb_t *fb = esp_camera_fb_get();
//         if (!fb) {
//             ESP_LOGW(TAG, "Camera capture failed - frame buffer overflow or camera issue");
//             overflow_count++;
            
//             // 如果连续失败太多次，增加延时
//             if (overflow_count > 10) {
//                 ESP_LOGW(TAG, "Too many overflows, increasing delay");
//                 vTaskDelay(pdMS_TO_TICKS(100));
//                 overflow_count = 0;
//             } else {
//                 vTaskDelay(pdMS_TO_TICKS(50));
//             }
//             continue;
//         }

//         // 重置溢出计数器
//         overflow_count = 0;
        
//         // 验证帧缓冲数据
//         if (fb->len == 0 || fb->buf == NULL) {
//             ESP_LOGW(TAG, "Invalid frame buffer");
//             esp_camera_fb_return(fb);
//             vTaskDelay(pdMS_TO_TICKS(50));
//             continue;
//         }

//         // 计算实际显示区域 - QQVGA是160x120，需要居中显示到135x240屏幕
//         int display_width = (fb->width > LCD_H_RES) ? LCD_H_RES : fb->width;
//         int display_height = (fb->height > LCD_V_RES) ? LCD_V_RES : fb->height;
        
//         // 计算居中偏移
//         int offset_x = (LCD_H_RES - display_width) / 2;
//         int offset_y = (LCD_V_RES - display_height) / 2;

//         // 显示图像到LCD
//         esp_lcd_panel_draw_bitmap(panel_handle, 
//                                 offset_x, offset_y, 
//                                 offset_x + display_width, offset_y + display_height, 
//                                 (uint16_t *)fb->buf);

//         // 释放帧缓冲区
//         esp_camera_fb_return(fb);
        
//         frame_count++;
        
//         // 每100帧输出一次统计信息
//         if (frame_count % 100 == 0) {
//             TickType_t current_time = xTaskGetTickCount();
//             if (last_frame_time > 0) {
//                 uint32_t time_diff = (current_time - last_frame_time) * portTICK_PERIOD_MS;
//                 float fps = 100000.0f / time_diff;  // 100帧的fps
//                 ESP_LOGI(TAG, "Frame %lu, FPS: %.2f, Size: %dx%d", 
//                         frame_count, fps, fb->width, fb->height);
//             }
//             last_frame_time = current_time;
//         }
        
//         // 控制帧率 - 目标约15-20fps以避免溢出
//         TickType_t process_time = xTaskGetTickCount() - start_time;
//         TickType_t target_delay = pdMS_TO_TICKS(50);  // 50ms = 20fps
        
//         if (process_time < target_delay) {
//             vTaskDelay(target_delay - process_time);
//         } else {
//             // 如果处理时间过长，给其他任务一点时间
//             vTaskDelay(pdMS_TO_TICKS(1));
//         }
//     }
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "Starting Camera-LCD Demo");
    
//     // 初始化LCD和摄像头
//     ESP_ERROR_CHECK(init_lcd());
//     ESP_ERROR_CHECK(init_camera());
    
//     // 创建摄像头显示任务
//     xTaskCreate(camera_display_task, "cam_disp_task", 4096, NULL, 5, NULL);
    
//     ESP_LOGI(TAG, "Camera-LCD Demo Started");
// }

//****************************************************正常显示,但是有彩色线条
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// LCD相关头文件
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_io.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"

// 摄像头相关头文件
#include "esp_camera.h"

static const char *TAG = "CAMERA_TO_LCD";

// ======================= 硬件配置区 ============================
// --- 1. LCD 引脚定义 ---
#define LCD_HOST            SPI2_HOST
#define LCD_PIXEL_CLOCK_HZ  (40 * 1000 * 1000)
#define LCD_PIN_NUM_SCLK    39
#define LCD_PIN_NUM_MOSI    40
#define LCD_PIN_NUM_RST     41
#define LCD_PIN_NUM_DC      42
#define LCD_PIN_NUM_CS      45
#define LCD_PIN_NUM_BK_LIGHT 47

// --- 2. 屏幕分辨率 ---
#define LCD_H_RES           135
#define LCD_V_RES           240
#define LCD_BK_LIGHT_ON_LEVEL  1

// --- 3. CAMERA 引脚定义 (根据您提供的引脚映射) ---
#define CAM_PIN_PWDN    -1   // Power Down引脚
#define CAM_PIN_RESET   4   // Reset引脚  
#define CAM_PIN_XCLK    -1  // 不使用外部时钟，摄像头有24MHz自带晶振
#define CAM_PIN_SIOD    2   // SCCB (I2C) SDA
#define CAM_PIN_SIOC    1   // SCCB (I2C) SCL

#define CAM_PIN_D7      9   // DVP Data 7
#define CAM_PIN_D6      10  // DVP Data 6  
#define CAM_PIN_D5      11  // DVP Data 5
#define CAM_PIN_D4      12  // DVP Data 4
#define CAM_PIN_D3      14  // DVP Data 3
#define CAM_PIN_D2      13  // DVP Data 2
#define CAM_PIN_D1      16  // DVP Data 1
#define CAM_PIN_D0      15  // DVP Data 0
#define CAM_PIN_VSYNC   6   // VSYNC
#define CAM_PIN_HREF    7   // HREF
#define CAM_PIN_PCLK    8   // PCLK
// ===================== 硬件配置区结束 ==========================

// 全局变量
static esp_lcd_panel_handle_t panel_handle = NULL;

static esp_err_t init_camera(void)
{
    // 摄像头配置结构体 - 针对24MHz自带晶振优化
    camera_config_t camera_config = {
        .pin_pwdn = CAM_PIN_PWDN,
        .pin_reset = CAM_PIN_RESET,
        .pin_xclk = CAM_PIN_XCLK,        // -1表示使用摄像头自带晶振
        .pin_sccb_sda = CAM_PIN_SIOD,
        .pin_sccb_scl = CAM_PIN_SIOC,

        .pin_d7 = CAM_PIN_D7,
        .pin_d6 = CAM_PIN_D6,
        .pin_d5 = CAM_PIN_D5,
        .pin_d4 = CAM_PIN_D4,
        .pin_d3 = CAM_PIN_D3,
        .pin_d2 = CAM_PIN_D2,
        .pin_d1 = CAM_PIN_D1,
        .pin_d0 = CAM_PIN_D0,
        .pin_vsync = CAM_PIN_VSYNC,
        .pin_href = CAM_PIN_HREF,
        .pin_pclk = CAM_PIN_PCLK,

        // 使用24MHz自带晶振，不需要设置XCLK频率
        .xclk_freq_hz = 24000000,        // 设置为24MHz匹配晶振
        .ledc_timer = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,

        // 像素格式和帧大小 - 调整为更合适的分辨率
        .pixel_format = PIXFORMAT_RGB565,
        .frame_size = FRAMESIZE_QVGA,     // 改为QVGA (320x240)，更好地利用屏幕
        
        // 帧缓冲配置 - 针对QVGA优化
        .jpeg_quality = 12,
        .fb_count = 2,                    // QVGA需要更多内存，减少到2个缓冲区
        .fb_location = CAMERA_FB_IN_PSRAM,
        .grab_mode = CAMERA_GRAB_LATEST,  // 获取最新帧，丢弃旧帧
    };

    ESP_LOGI(TAG, "Initializing camera with 24MHz onboard crystal");
    ESP_LOGI(TAG, "Pin configuration: D0=%d, D7=%d, PCLK=%d, VSYNC=%d", 
             CAM_PIN_D0, CAM_PIN_D7, CAM_PIN_PCLK, CAM_PIN_VSYNC);

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera Init Failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "Camera Init OK");
    
    // 获取摄像头传感器信息并进行24MHz晶振优化
    sensor_t *s = esp_camera_sensor_get();
    if (s) {
        ESP_LOGI(TAG, "Camera sensor detected: ID=0x%02X", s->id.PID);
        
        // OV5640针对24MHz晶振的特殊配置
        if (s->id.PID == OV5640_PID) {
            ESP_LOGI(TAG, "Configuring OV5640 for 24MHz crystal and QVGA");
            
            // 设置帧大小为QVGA
            s->set_framesize(s, FRAMESIZE_QVGA);
            
            // 设置质量
            s->set_quality(s, 10);
            
            // 针对24MHz晶振和QVGA的优化配置
            // 更保守的PLL设置以避免数据溢出
            
            // PLL控制寄存器 - 更保守的设置
            s->set_reg(s, 0x3037, 0xff, 0x03);  // PLL root divider = 4
            s->set_reg(s, 0x3036, 0xff, 0x69);  // PLL multiplier = 105
            s->set_reg(s, 0x3035, 0xff, 0x21);  // PLL pre-divider = 2
            s->set_reg(s, 0x3034, 0xff, 0x1a);  // PLL charge pump control
            
            // 系统时钟分频器 - 大幅降低像素时钟
            s->set_reg(s, 0x3108, 0xff, 0x01);  // PCLK root divider
            s->set_reg(s, 0x3824, 0xff, 0x04);  // 增加PCLK分频
            
            // QVGA窗口设置 - 确保正确的图像输出
            s->set_reg(s, 0x3800, 0xff, 0x00);  // HS[11:8]
            s->set_reg(s, 0x3801, 0xff, 0x00);  // HS[7:0] 
            s->set_reg(s, 0x3802, 0xff, 0x00);  // VS[11:8]
            s->set_reg(s, 0x3803, 0xff, 0x00);  // VS[7:0]
            s->set_reg(s, 0x3804, 0xff, 0x0a);  // HW[11:8] 
            s->set_reg(s, 0x3805, 0xff, 0x3f);  // HW[7:0] = 2623
            s->set_reg(s, 0x3806, 0xff, 0x07);  // VH[11:8]
            s->set_reg(s, 0x3807, 0xff, 0x9f);  // VH[7:0] = 1951
            
            // 输出大小设置为QVGA (320x240)
            s->set_reg(s, 0x3808, 0xff, 0x01);  // DVP output horizontal width[11:8]
            s->set_reg(s, 0x3809, 0xff, 0x40);  // DVP output horizontal width[7:0] = 320
            s->set_reg(s, 0x380a, 0xff, 0x00);  // DVP output vertical height[11:8] 
            s->set_reg(s, 0x380b, 0xff, 0xf0);  // DVP output vertical height[7:0] = 240
            
            // 极大幅度降低帧率以防止溢出
            // VTS (Vertical Total Size) - 大幅增加
            s->set_reg(s, 0x380e, 0xff, 0x07);  // VTS[15:8] 
            s->set_reg(s, 0x380f, 0xff, 0xd0);  // VTS[7:0] = 2000行 (正常约500)
            
            // HTS (Horizontal Total Size) - 适度增加
            s->set_reg(s, 0x380c, 0xff, 0x09);  // HTS[15:8]
            s->set_reg(s, 0x380d, 0xff, 0xc4);  // HTS[7:0] = 2500像素
            
            // ISP控制 - 确保正确的数据格式
            s->set_reg(s, 0x5001, 0xff, 0xa3);  // ISP control
            
            // 等待配置生效
            vTaskDelay(pdMS_TO_TICKS(300));
            
            ESP_LOGI(TAG, "OV5640 QVGA 24MHz crystal configuration applied");
        }
    }
    
    return ESP_OK;
}

static esp_err_t init_lcd(void)
{
    // 初始化背光引脚
    gpio_set_direction(LCD_PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);

    // 初始化SPI总线
    spi_bus_config_t buscfg = {
        .sclk_io_num = LCD_PIN_NUM_SCLK,
        .mosi_io_num = LCD_PIN_NUM_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * LCD_V_RES * 2,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_handle_t io_handle = NULL;
    
    // 修复：使用正确的esp_lcd_panel_io_spi_config_t结构体
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = LCD_PIN_NUM_DC,
        .cs_gpio_num = LCD_PIN_NUM_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
        .on_color_trans_done = NULL,
        .user_ctx = NULL,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

    // 修复：使用正确的esp_lcd_panel_dev_config_t结构体
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_PIN_NUM_RST,
        .rgb_endian = LCD_RGB_ENDIAN_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));
    
    // LCD初始化序列
    esp_lcd_panel_reset(panel_handle);
    esp_lcd_panel_init(panel_handle);
    esp_lcd_panel_invert_color(panel_handle, true);
    // esp_lcd_panel_swap_xy(panel_handle, true);
    // esp_lcd_panel_mirror(panel_handle, true, false);
    
    // 为135x240屏幕设置偏移，可能需要根据具体屏幕调整
    esp_lcd_panel_set_gap(panel_handle, 53, 40);
    
    esp_lcd_panel_disp_on_off(panel_handle, true);

    // 打开背光
    gpio_set_level(LCD_PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL);
    
    ESP_LOGI(TAG, "LCD Init OK");
    return ESP_OK;
}

void camera_display_task(void *pvParameters)
{
    TickType_t last_frame_time = 0;
    uint32_t frame_count = 0;
    uint32_t overflow_count = 0;
    uint32_t success_count = 0;
    
    ESP_LOGI(TAG, "Camera display task started for 24MHz crystal camera");
    
    while (1) {
        TickType_t start_time = xTaskGetTickCount();
        
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            ESP_LOGW(TAG, "Camera capture failed - frame buffer overflow");
            overflow_count++;
            
            // 针对24MHz晶振的自适应延时策略
            if (overflow_count > 5) {
                ESP_LOGW(TAG, "High overflow rate (%lu), increasing delay significantly", overflow_count);
                vTaskDelay(pdMS_TO_TICKS(200));  // 增加到200ms
                overflow_count = 0;
            } else if (overflow_count > 2) {
                vTaskDelay(pdMS_TO_TICKS(100));  // 中等延时
            } else {
                vTaskDelay(pdMS_TO_TICKS(80));   // 基础延时，针对24MHz优化
            }
            continue;
        }

        // 成功获取帧
        overflow_count = 0;
        success_count++;
        
        // 验证帧缓冲数据
        if (fb->len == 0 || fb->buf == NULL) {
            ESP_LOGW(TAG, "Invalid frame buffer");
            esp_camera_fb_return(fb);
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        // 计算显示区域和缩放 - QVGA(320x240)到LCD(135x240)
        int src_width = fb->width;   // 320
        int src_height = fb->height; // 240
        
        // LCD屏幕是135x240，QVGA是320x240
        // 高度正好匹配，宽度需要缩放：320->135，比例约为0.42
        
        int display_height = LCD_V_RES;  // 使用完整高度240
        int display_width = LCD_H_RES;   // 使用完整宽度135
        
        // 由于需要缩放，我们使用简单的像素跳跃采样
        // 创建临时缓冲区存储缩放后的图像
        static uint16_t *scaled_buffer = NULL;
        if (!scaled_buffer) {
            scaled_buffer = (uint16_t*)heap_caps_malloc(LCD_H_RES * LCD_V_RES * 2, MALLOC_CAP_DMA);
            if (!scaled_buffer) {
                ESP_LOGE(TAG, "Failed to allocate scaled buffer");
                esp_camera_fb_return(fb);
                vTaskDelay(pdMS_TO_TICKS(100));
                continue;
            }
        }
        
        // 执行简单的最近邻缩放
        uint16_t *src_pixels = (uint16_t *)fb->buf;
        float x_ratio = (float)src_width / (float)display_width;   // 320/135 ≈ 2.37
        float y_ratio = (float)src_height / (float)display_height; // 240/240 = 1.0
        
        for (int y = 0; y < display_height; y++) {
            for (int x = 0; x < display_width; x++) {
                int src_x = (int)(x * x_ratio);
                int src_y = (int)(y * y_ratio);
                
                // 边界检查
                if (src_x >= src_width) src_x = src_width - 1;
                if (src_y >= src_height) src_y = src_height - 1;
                
                // 复制像素，注意RGB565的字节序
                uint16_t pixel = src_pixels[src_y * src_width + src_x];
                scaled_buffer[y * display_width + x] = pixel;
            }
        }

        // 显示缩放后的图像到LCD (全屏显示)
        esp_lcd_panel_draw_bitmap(panel_handle, 
                                0, 0, 
                                display_width, display_height, 
                                scaled_buffer);

        // 释放帧缓冲区
        esp_camera_fb_return(fb);
        
        frame_count++;
        
        // 每50帧输出一次统计信息（因为24MHz帧率可能更高）
        if (frame_count % 50 == 0) {
            TickType_t current_time = xTaskGetTickCount();
            if (last_frame_time > 0) {
                uint32_t time_diff = (current_time - last_frame_time) * portTICK_PERIOD_MS;
                float fps = 50000.0f / time_diff;  // 50帧的fps
                ESP_LOGI(TAG, "Frame %lu, FPS: %.2f, Success: %lu, Size: %dx%d", 
                        frame_count, fps, success_count, fb->width, fb->height);
                success_count = 0;  // 重置成功计数
            }
            last_frame_time = current_time;
        }
        
        // 针对QVGA的帧率控制 - 目标约8-10fps以防止溢出
        TickType_t process_time = xTaskGetTickCount() - start_time;
        TickType_t target_delay = pdMS_TO_TICKS(120);  // 120ms ≈ 8fps，给QVGA更多缓冲时间
        
        if (process_time < target_delay) {
            vTaskDelay(target_delay - process_time);
        } else {
            // 如果处理时间过长，强制给其他任务时间
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting Camera-LCD Demo");
    
    // 初始化LCD和摄像头
    ESP_ERROR_CHECK(init_lcd());
    ESP_ERROR_CHECK(init_camera());
    
    // 创建摄像头显示任务
    xTaskCreate(camera_display_task, "cam_disp_task", 2*4096, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "Camera-LCD Demo Started");
}




// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_log.h"
// #include "driver/gpio.h"
// #include "sdkconfig.h"

// // LCD相关头文件
// #include "esp_lcd_panel_ops.h"
// #include "esp_lcd_panel_vendor.h"
// #include "esp_lcd_panel_io.h"
// #include "driver/spi_master.h"
// #include "esp_heap_caps.h"

// // 摄像头相关头文件
// #include "esp_camera.h"

// static const char *TAG = "CAMERA_TO_LCD";

// // ======================= 硬件配置区 ============================
// // --- 1. LCD 引脚定义 ---
// #define LCD_HOST            SPI2_HOST
// #define LCD_PIXEL_CLOCK_HZ  (40 * 1000 * 1000)
// #define LCD_PIN_NUM_SCLK    39
// #define LCD_PIN_NUM_MOSI    40
// #define LCD_PIN_NUM_RST     41
// #define LCD_PIN_NUM_DC      42
// #define LCD_PIN_NUM_CS      45
// #define LCD_PIN_NUM_BK_LIGHT 47

// // --- 2. 屏幕分辨率 ---
// #define LCD_H_RES           135
// #define LCD_V_RES           240
// #define LCD_BK_LIGHT_ON_LEVEL  1

// // --- 3. CAMERA 引脚定义 (根据您提供的引脚映射) ---
// #define CAM_PIN_PWDN    5   // Power Down引脚
// #define CAM_PIN_RESET   4   // Reset引脚  
// #define CAM_PIN_XCLK    -1  // 不使用外部时钟，摄像头有24MHz自带晶振
// #define CAM_PIN_SIOD    2   // SCCB (I2C) SDA
// #define CAM_PIN_SIOC    1   // SCCB (I2C) SCL

// #define CAM_PIN_D7      9   // DVP Data 7
// #define CAM_PIN_D6      10  // DVP Data 6  
// #define CAM_PIN_D5      11  // DVP Data 5
// #define CAM_PIN_D4      12  // DVP Data 4
// #define CAM_PIN_D3      14  // DVP Data 3
// #define CAM_PIN_D2      13  // DVP Data 2
// #define CAM_PIN_D1      16  // DVP Data 1
// #define CAM_PIN_D0      15  // DVP Data 0
// #define CAM_PIN_VSYNC   6   // VSYNC
// #define CAM_PIN_HREF    7   // HREF
// #define CAM_PIN_PCLK    8   // PCLK
// // ===================== 硬件配置区结束 ==========================

// // 全局变量
// static esp_lcd_panel_handle_t panel_handle = NULL;

// static esp_err_t init_camera(void)
// {
//     // 摄像头配置结构体 - 针对24MHz自带晶振优化
//     camera_config_t camera_config = {
//         .pin_pwdn = CAM_PIN_PWDN,
//         .pin_reset = CAM_PIN_RESET,
//         .pin_xclk = CAM_PIN_XCLK,        // -1表示使用摄像头自带晶振
//         .pin_sccb_sda = CAM_PIN_SIOD,
//         .pin_sccb_scl = CAM_PIN_SIOC,

//         .pin_d7 = CAM_PIN_D7,
//         .pin_d6 = CAM_PIN_D6,
//         .pin_d5 = CAM_PIN_D5,
//         .pin_d4 = CAM_PIN_D4,
//         .pin_d3 = CAM_PIN_D3,
//         .pin_d2 = CAM_PIN_D2,
//         .pin_d1 = CAM_PIN_D1,
//         .pin_d0 = CAM_PIN_D0,
//         .pin_vsync = CAM_PIN_VSYNC,
//         .pin_href = CAM_PIN_HREF,
//         .pin_pclk = CAM_PIN_PCLK,

//         // 使用24MHz自带晶振，不需要设置XCLK频率
//         .xclk_freq_hz = 24000000,        // 设置为24MHz匹配晶振
//         .ledc_timer = LEDC_TIMER_0,
//         .ledc_channel = LEDC_CHANNEL_0,

//         // 像素格式和帧大小 - 调整为更合适的分辨率
//         .pixel_format = PIXFORMAT_RGB565,
//         .frame_size = FRAMESIZE_QVGA,     // 改为QVGA (320x240)，更好地利用屏幕
        
//         // 帧缓冲配置 - 针对QVGA优化
//         .jpeg_quality = 12,
//         .fb_count = 2,                    // QVGA需要更多内存，减少到2个缓冲区
//         .fb_location = CAMERA_FB_IN_PSRAM,
//         .grab_mode = CAMERA_GRAB_LATEST,  // 获取最新帧，丢弃旧帧
//     };

//     ESP_LOGI(TAG, "Initializing camera with 24MHz onboard crystal");
//     ESP_LOGI(TAG, "Pin configuration: D0=%d, D7=%d, PCLK=%d, VSYNC=%d", 
//              CAM_PIN_D0, CAM_PIN_D7, CAM_PIN_PCLK, CAM_PIN_VSYNC);

//     esp_err_t err = esp_camera_init(&camera_config);
//     if (err != ESP_OK) {
//         ESP_LOGE(TAG, "Camera Init Failed: %s", esp_err_to_name(err));
//         return err;
//     }
    
//     ESP_LOGI(TAG, "Camera Init OK");
    
//     // 获取摄像头传感器信息并进行24MHz晶振优化
//     sensor_t *s = esp_camera_sensor_get();
//     if (s) {
//         ESP_LOGI(TAG, "Camera sensor detected: ID=0x%02X", s->id.PID);
        
//         // OV5640针对24MHz晶振的特殊配置
//         if (s->id.PID == OV5640_PID) {
//             ESP_LOGI(TAG, "Configuring OV5640 for 24MHz crystal and QVGA");
            
//             // 设置帧大小为QVGA
//             s->set_framesize(s, FRAMESIZE_QVGA);
            
//             // 设置质量
//             s->set_quality(s, 10);
            
//             // 针对24MHz晶振和QVGA的优化配置
//             // 更保守的PLL设置以避免数据溢出
            
//             // PLL控制寄存器 - 更保守的设置
//             s->set_reg(s, 0x3037, 0xff, 0x03);  // PLL root divider = 4
//             s->set_reg(s, 0x3036, 0xff, 0x69);  // PLL multiplier = 105
//             s->set_reg(s, 0x3035, 0xff, 0x21);  // PLL pre-divider = 2
//             s->set_reg(s, 0x3034, 0xff, 0x1a);  // PLL charge pump control
            
//             // 系统时钟分频器 - 大幅降低像素时钟
//             s->set_reg(s, 0x3108, 0xff, 0x01);  // PCLK root divider
//             s->set_reg(s, 0x3824, 0xff, 0x04);  // 增加PCLK分频
            
//             // QVGA窗口设置 - 确保正确的图像输出
//             s->set_reg(s, 0x3800, 0xff, 0x00);  // HS[11:8]
//             s->set_reg(s, 0x3801, 0xff, 0x00);  // HS[7:0] 
//             s->set_reg(s, 0x3802, 0xff, 0x00);  // VS[11:8]
//             s->set_reg(s, 0x3803, 0xff, 0x00);  // VS[7:0]
//             s->set_reg(s, 0x3804, 0xff, 0x0a);  // HW[11:8] 
//             s->set_reg(s, 0x3805, 0xff, 0x3f);  // HW[7:0] = 2623
//             s->set_reg(s, 0x3806, 0xff, 0x07);  // VH[11:8]
//             s->set_reg(s, 0x3807, 0xff, 0x9f);  // VH[7:0] = 1951
            
//             // 输出大小设置为QVGA (320x240)
//             s->set_reg(s, 0x3808, 0xff, 0x01);  // DVP output horizontal width[11:8]
//             s->set_reg(s, 0x3809, 0xff, 0x40);  // DVP output horizontal width[7:0] = 320
//             s->set_reg(s, 0x380a, 0xff, 0x00);  // DVP output vertical height[11:8] 
//             s->set_reg(s, 0x380b, 0xff, 0xf0);  // DVP output vertical height[7:0] = 240
            
//             // 极大幅度降低帧率以防止溢出
//             // VTS (Vertical Total Size) - 大幅增加
//             s->set_reg(s, 0x380e, 0xff, 0x07);  // VTS[15:8] 
//             s->set_reg(s, 0x380f, 0xff, 0xd0);  // VTS[7:0] = 2000行 (正常约500)
            
//             // HTS (Horizontal Total Size) - 适度增加
//             s->set_reg(s, 0x380c, 0xff, 0x09);  // HTS[15:8]
//             s->set_reg(s, 0x380d, 0xff, 0xc4);  // HTS[7:0] = 2500像素
            
//             // ISP控制 - 确保正确的数据格式
//             s->set_reg(s, 0x5001, 0xff, 0xa3);  // ISP control
            
//             // 添加额外的稳定性配置
            
//             // DVP接口控制 - 确保稳定的数据传输
//             s->set_reg(s, 0x4300, 0xff, 0x30);  // DVP control - RGB565 output
//             s->set_reg(s, 0x4740, 0xff, 0x21);  // DVP control register
            
//             // 时钟域稳定性设置
//             s->set_reg(s, 0x3824, 0xff, 0x02);  // PCLK period = 2，进一步降低像素时钟
//             s->set_reg(s, 0x5000, 0xff, 0xa7);  // ISP control - enable lens correction
            
//             // 增强的误差纠正
//             s->set_reg(s, 0x5001, 0xff, 0xa3);  // ISP control - enable AWB, AEC
//             s->set_reg(s, 0x3a0f, 0xff, 0x30);  // AEC control - stable AEC
//             s->set_reg(s, 0x3a10, 0xff, 0x28);  // AEC control
//             s->set_reg(s, 0x3a1b, 0xff, 0x30);  // AEC control
//             s->set_reg(s, 0x3a1e, 0xff, 0x26);  // AEC control
//             s->set_reg(s, 0x3a11, 0xff, 0x60);  // AEC control
//             s->set_reg(s, 0x3a1f, 0xff, 0x14);  // AEC control
            
//             // 数据同步和完整性设置
//             s->set_reg(s, 0x4407, 0xff, 0x04);  // quantization scale factor
//             s->set_reg(s, 0x460b, 0xff, 0x35);  // debug mode, bit[7:0]
//             s->set_reg(s, 0x460c, 0xff, 0x22);  // debug mode, bit[7:0]
            
//             // 极大幅度降低帧率以确保数据完整性
//             // VTS (Vertical Total Size) - 设置为最大值确保极低帧率
//             s->set_reg(s, 0x380e, 0xff, 0x0f);  // VTS[15:8] 
//             s->set_reg(s, 0x380f, 0xff, 0xa0);  // VTS[7:0] = 4000行 (极低帧率约2-3fps)
            
//             // 等待所有配置生效
//             vTaskDelay(pdMS_TO_TICKS(500));  // 增加等待时间
            
//             ESP_LOGI(TAG, "OV5640 QVGA 24MHz crystal configuration applied");
//         }
//     }
    
//     return ESP_OK;
// }

// static esp_err_t init_lcd(void)
// {
//     // 初始化背光引脚
//     gpio_set_direction(LCD_PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);

//     // 初始化SPI总线
//     spi_bus_config_t buscfg = {
//         .sclk_io_num = LCD_PIN_NUM_SCLK,
//         .mosi_io_num = LCD_PIN_NUM_MOSI,
//         .miso_io_num = -1,
//         .quadwp_io_num = -1,
//         .quadhd_io_num = -1,
//         .max_transfer_sz = LCD_H_RES * LCD_V_RES * 2,
//     };
//     ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

//     esp_lcd_panel_io_handle_t io_handle = NULL;
    
//     // 修复：使用正确的esp_lcd_panel_io_spi_config_t结构体
//     esp_lcd_panel_io_spi_config_t io_config = {
//         .dc_gpio_num = LCD_PIN_NUM_DC,
//         .cs_gpio_num = LCD_PIN_NUM_CS,
//         .pclk_hz = LCD_PIXEL_CLOCK_HZ,
//         .lcd_cmd_bits = 8,
//         .lcd_param_bits = 8,
//         .spi_mode = 0,
//         .trans_queue_depth = 10,
//         .on_color_trans_done = NULL,
//         .user_ctx = NULL,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

//     // 修复：使用正确的esp_lcd_panel_dev_config_t结构体
//     esp_lcd_panel_dev_config_t panel_config = {
//         .reset_gpio_num = LCD_PIN_NUM_RST,
//         .rgb_endian = LCD_RGB_ENDIAN_RGB,
//         .bits_per_pixel = 16,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));
    
//     // LCD初始化序列
//     esp_lcd_panel_reset(panel_handle);
//     esp_lcd_panel_init(panel_handle);
//     esp_lcd_panel_invert_color(panel_handle, true);
//     esp_lcd_panel_swap_xy(panel_handle, true);
//     esp_lcd_panel_mirror(panel_handle, true, false);
    
//     // 为135x240屏幕设置偏移，可能需要根据具体屏幕调整
//     esp_lcd_panel_set_gap(panel_handle, 52, 40);
    
//     esp_lcd_panel_disp_on_off(panel_handle, true);

//     // 打开背光
//     gpio_set_level(LCD_PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL);
    
//     ESP_LOGI(TAG, "LCD Init OK");
//     return ESP_OK;
// }

// void camera_display_task(void *pvParameters)
// {
//     TickType_t last_frame_time = 0;
//     uint32_t frame_count = 0;
//     uint32_t overflow_count = 0;
//     uint32_t success_count = 0;
//     uint32_t color_error_count = 0;
    
//     ESP_LOGI(TAG, "Camera display task started for 24MHz crystal camera");
    
//     // 分配两个缩放缓冲区进行双缓冲
//     uint16_t *scaled_buffer_1 = (uint16_t*)heap_caps_malloc(LCD_H_RES * LCD_V_RES * 2, MALLOC_CAP_DMA);
//     uint16_t *scaled_buffer_2 = (uint16_t*)heap_caps_malloc(LCD_H_RES * LCD_V_RES * 2, MALLOC_CAP_DMA);
//     uint16_t *current_buffer = scaled_buffer_1;
//     bool use_buffer_1 = true;
    
//     if (!scaled_buffer_1 || !scaled_buffer_2) {
//         ESP_LOGE(TAG, "Failed to allocate dual scale buffers");
//         return;
//     }
    
//     ESP_LOGI(TAG, "Dual buffer system initialized");
    
//     while (1) {
//         TickType_t start_time = xTaskGetTickCount();
        
//         camera_fb_t *fb = esp_camera_fb_get();
//         if (!fb) {
//             ESP_LOGW(TAG, "Camera capture failed - frame buffer overflow");
//             overflow_count++;
            
//             // 针对24MHz晶振的自适应延时策略
//             if (overflow_count > 5) {
//                 ESP_LOGW(TAG, "High overflow rate (%lu), increasing delay significantly", overflow_count);
//                 vTaskDelay(pdMS_TO_TICKS(200));
//                 overflow_count = 0;
//             } else if (overflow_count > 2) {
//                 vTaskDelay(pdMS_TO_TICKS(100));
//             } else {
//                 vTaskDelay(pdMS_TO_TICKS(80));
//             }
//             continue;
//         }

//         // 成功获取帧
//         overflow_count = 0;
//         success_count++;
        
//         // 验证帧缓冲数据完整性
//         if (fb->len == 0 || fb->buf == NULL) {
//             ESP_LOGW(TAG, "Invalid frame buffer");
//             esp_camera_fb_return(fb);
//             vTaskDelay(pdMS_TO_TICKS(50));
//             continue;
//         }
        
//         // 验证帧缓冲数据大小是否正确 (QVGA应该是320*240*2=153600字节)
//         if (fb->len != (fb->width * fb->height * 2)) {
//             ESP_LOGW(TAG, "Frame size mismatch: expected %d, got %d", 
//                      fb->width * fb->height * 2, fb->len);
//             color_error_count++;
//             esp_camera_fb_return(fb);
//             vTaskDelay(pdMS_TO_TICKS(50));
//             continue;
//         }

//         // 选择当前要写入的缓冲区
//         current_buffer = use_buffer_1 ? scaled_buffer_1 : scaled_buffer_2;
        
//         // 计算显示区域和缩放 - QVGA(320x240)到LCD(135x240)
//         int src_width = fb->width;   // 320
//         int src_height = fb->height; // 240
        
//         int display_height = LCD_V_RES;  // 使用完整高度240
//         int display_width = LCD_H_RES;   // 使用完整宽度135
        
//         // 执行改进的最近邻缩放，添加数据完整性检查
//         uint16_t *src_pixels = (uint16_t *)fb->buf;
//         float x_ratio = (float)src_width / (float)display_width;   // 320/135 ≈ 2.37
//         float y_ratio = (float)src_height / (float)display_height; // 240/240 = 1.0
        
//         bool scaling_error = false;
        
//         for (int y = 0; y < display_height && !scaling_error; y++) {
//             for (int x = 0; x < display_width && !scaling_error; x++) {
//                 int src_x = (int)(x * x_ratio);
//                 int src_y = (int)(y * y_ratio);
                
//                 // 严格的边界检查
//                 if (src_x >= src_width || src_y >= src_height || src_x < 0 || src_y < 0) {
//                     scaling_error = true;
//                     break;
//                 }
                
//                 // 计算源像素索引
//                 int src_index = src_y * src_width + src_x;
//                 int dst_index = y * display_width + x;
                
//                 // 验证索引范围
//                 if (src_index >= (fb->len / 2) || dst_index >= (LCD_H_RES * LCD_V_RES)) {
//                     scaling_error = true;
//                     break;
//                 }
                
//                 // 读取像素并验证RGB565格式合理性
//                 uint16_t pixel = src_pixels[src_index];
                
//                 // 简单的像素合理性检查：避免明显异常的颜色值
//                 // 检查是否为可能的字节序错误模式
//                 uint8_t r = (pixel >> 11) & 0x1F;
//                 uint8_t g = (pixel >> 5) & 0x3F;
//                 uint8_t b = pixel & 0x1F;
                
//                 // 如果检测到可能的字节序错误，尝试修复
//                 if ((r == 0 && g == 0 && b == 0) || (r == 0x1F && g == 0x3F && b == 0x1F)) {
//                     // 可能的全黑或全白异常，检查字节序
//                     uint16_t swapped = ((pixel & 0xFF) << 8) | ((pixel >> 8) & 0xFF);
//                     uint8_t r_swap = (swapped >> 11) & 0x1F;
//                     uint8_t g_swap = (swapped >> 5) & 0x3F;
//                     uint8_t b_swap = swapped & 0x1F;
                    
//                     // 如果交换字节序后看起来更合理，则使用交换后的值
//                     if (r_swap != r || g_swap != g || b_swap != b) {
//                         pixel = swapped;
//                         color_error_count++;
//                     }
//                 }
                
//                 // 写入目标缓冲区
//                 current_buffer[dst_index] = pixel;
//             }
//         }
        
//         if (scaling_error) {
//             ESP_LOGW(TAG, "Scaling error detected, skipping frame");
//             esp_camera_fb_return(fb);
//             vTaskDelay(pdMS_TO_TICKS(50));
//             continue;
//         }

//         // 显示缩放后的图像到LCD (全屏显示)
//         esp_err_t lcd_err = esp_lcd_panel_draw_bitmap(panel_handle, 
//                                                     0, 0, 
//                                                     display_width, display_height, 
//                                                     current_buffer);
        
//         if (lcd_err != ESP_OK) {
//             ESP_LOGW(TAG, "LCD display error: %s", esp_err_to_name(lcd_err));
//         }

//         // 释放帧缓冲区
//         esp_camera_fb_return(fb);
        
//         // 切换缓冲区
//         use_buffer_1 = !use_buffer_1;
        
//         frame_count++;
        
//         // 每50帧输出一次统计信息（因为24MHz帧率可能更高）
//         if (frame_count % 50 == 0) {
//             TickType_t current_time = xTaskGetTickCount();
//             if (last_frame_time > 0) {
//                 uint32_t time_diff = (current_time - last_frame_time) * portTICK_PERIOD_MS;
//                 float fps = 50000.0f / time_diff;  // 50帧的fps
//                 ESP_LOGI(TAG, "Frame %lu, FPS: %.2f, Success: %lu, ColorErr: %lu, Size: %dx%d", 
//                         frame_count, fps, success_count, color_error_count, fb->width, fb->height);
//                 success_count = 0;  // 重置成功计数
//                 color_error_count = 0;  // 重置颜色错误计数
//             }
//             last_frame_time = current_time;
//         }
        
//         // 针对QVGA的帧率控制 - 目标约8-10fps以防止溢出
//         TickType_t process_time = xTaskGetTickCount() - start_time;
//         TickType_t target_delay = pdMS_TO_TICKS(120);  // 120ms ≈ 8fps，给QVGA更多缓冲时间
        
//         if (process_time < target_delay) {
//             vTaskDelay(target_delay - process_time);
//         } else {
//             // 如果处理时间过长，强制给其他任务时间
//             vTaskDelay(pdMS_TO_TICKS(20));
//         }
//     }
    
//     // 清理内存
//     if (scaled_buffer_1) heap_caps_free(scaled_buffer_1);
//     if (scaled_buffer_2) heap_caps_free(scaled_buffer_2);
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "Starting Camera-LCD Demo");
    
//     // 初始化LCD和摄像头
//     ESP_ERROR_CHECK(init_lcd());
//     ESP_ERROR_CHECK(init_camera());
    
//     // 创建摄像头显示任务
//     xTaskCreate(camera_display_task, "cam_disp_task", 3*4096, NULL, 5, NULL);
    
//     ESP_LOGI(TAG, "Camera-LCD Demo Started");
// }