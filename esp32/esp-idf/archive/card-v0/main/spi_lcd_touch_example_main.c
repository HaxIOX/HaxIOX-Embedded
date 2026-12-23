// #include <stdio.h>
// #include <unistd.h>
// #include <sys/lock.h>
// #include <sys/param.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_timer.h"
// #include "esp_lcd_panel_io.h"
// #include "esp_lcd_panel_vendor.h"
// #include "esp_lcd_panel_ops.h"
// #include "driver/gpio.h"
// #include "driver/spi_master.h"
// #include "esp_err.h"
// #include "esp_log.h"
// #include "lvgl.h"
// #include "esp_camera.h"
// #include "lvgl_ui.h"



// #define BUTTON_UP_PIN GPIO_NUM_5
// #define BUTTON_DOWN_PIN GPIO_NUM_17
// #define BUTTON_CONFIRM_PIN GPIO_NUM_18

// static const char *TAG = "main";

// // Using SPI2 in the example
// #define LCD_HOST SPI2_HOST

// // LCD配置
// #define EXAMPLE_LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)
// #define EXAMPLE_LCD_BK_LIGHT_ON_LEVEL 1
// #define EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL

// #define EXAMPLE_PIN_NUM_SCLK 39
// #define EXAMPLE_PIN_NUM_MOSI 40
// #define EXAMPLE_PIN_NUM_LCD_RST 41
// #define EXAMPLE_PIN_NUM_LCD_DC 42
// #define EXAMPLE_PIN_NUM_LCD_CS 45
// #define EXAMPLE_PIN_NUM_BK_LIGHT 47

// // #define EXAMPLE_PIN_NUM_SCLK 43
// // #define EXAMPLE_PIN_NUM_MOSI 44
// // #define EXAMPLE_PIN_NUM_LCD_RST 48
// // #define EXAMPLE_PIN_NUM_LCD_DC 47
// // #define EXAMPLE_PIN_NUM_LCD_CS 21

// // #define CAM_PIN_PWDN -1 // Power Down引脚
// // #define CAM_PIN_RESET 14 // Reset引脚
// // #define CAM_PIN_XCLK 15 // 不使用外部时钟，摄像头有24MHz自带晶振
// // #define CAM_PIN_SIOD 4  // SCCB (I2C) SDA
// // #define CAM_PIN_SIOC 5 // SCCB (I2C) SCL

// // #define CAM_PIN_D7 16    // DVP Data 7
// // #define CAM_PIN_D6 17   // DVP Data 6
// // #define CAM_PIN_D5 18   // DVP Data 5
// // #define CAM_PIN_D4 12   // DVP Data 4
// // #define CAM_PIN_D3 10   // DVP Data 3
// // #define CAM_PIN_D2 8   // DVP Data 2
// // #define CAM_PIN_D1 9   // DVP Data 1
// // #define CAM_PIN_D0 11   // DVP Data 0
// // #define CAM_PIN_VSYNC 6 // VSYNC
// // #define CAM_PIN_HREF 7  // HREF
// // #define CAM_PIN_PCLK 13  // PCLK


// #define EXAMPLE_LCD_H_RES 135
// #define EXAMPLE_LCD_V_RES 240

// int x_offset = 52;
// int y_offset = 40;

// #define EXAMPLE_LCD_CMD_BITS 8
// #define EXAMPLE_LCD_PARAM_BITS 8

// #define EXAMPLE_LVGL_DRAW_BUF_LINES 20
// #define EXAMPLE_LVGL_TICK_PERIOD_MS 2
// #define EXAMPLE_LVGL_TASK_MAX_DELAY_MS 500
// #define EXAMPLE_LVGL_TASK_MIN_DELAY_MS 1000 / CONFIG_FREERTOS_HZ
// #define EXAMPLE_LVGL_TASK_STACK_SIZE (8 * 1024)
// #define EXAMPLE_LVGL_TASK_PRIORITY 2

// // CAMERA引脚定义 - 使用参考程序的配置
// #define CAM_PIN_PWDN -1 // Power Down引脚
// #define CAM_PIN_RESET 4 // Reset引脚
// #define CAM_PIN_XCLK -1 // 不使用外部时钟，摄像头有24MHz自带晶振
// #define CAM_PIN_SIOD 2  // SCCB (I2C) SDA
// #define CAM_PIN_SIOC 1  // SCCB (I2C) SCL

// #define CAM_PIN_D7 9    // DVP Data 7
// #define CAM_PIN_D6 10   // DVP Data 6
// #define CAM_PIN_D5 11   // DVP Data 5
// #define CAM_PIN_D4 12   // DVP Data 4
// #define CAM_PIN_D3 14   // DVP Data 3
// #define CAM_PIN_D2 13   // DVP Data 2
// #define CAM_PIN_D1 16   // DVP Data 1
// #define CAM_PIN_D0 15   // DVP Data 0
// #define CAM_PIN_VSYNC 6 // VSYNC
// #define CAM_PIN_HREF 7  // HREF
// #define CAM_PIN_PCLK 8  // PCLK

// // 全局变量声明
// static bool camera_initialized = false;
// static bool camera_running = false;
// static TaskHandle_t camera_task_handle = NULL;
// static lv_obj_t *camera_img = NULL;
// static lv_img_dsc_t camera_img_dsc;
// static uint16_t *scaled_buffer = NULL; // 缩放缓冲区

// // LVGL库不是线程安全的，使用互斥锁保护
// static _lock_t lvgl_api_lock;

// // 摄像头配置 - 完全参考正常显示程序的配置
// static camera_config_t camera_config = {
//     .pin_pwdn = CAM_PIN_PWDN,
//     .pin_reset = CAM_PIN_RESET,
//     .pin_xclk = CAM_PIN_XCLK, // -1表示使用摄像头自带晶振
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

//     // 关键修改：完全使用参考程序的配置
//     .xclk_freq_hz = 20000000, // 24MHz匹配晶振
//     .ledc_timer = LEDC_TIMER_0,
//     .ledc_channel = LEDC_CHANNEL_0,

//     .pixel_format = PIXFORMAT_RGB565,
//     .frame_size = FRAMESIZE_QVGA, // 改为QVGA (320x240)
//     .jpeg_quality = 12,
//     .fb_count = 2,
//     .fb_location = CAMERA_FB_IN_PSRAM,
//     .grab_mode = CAMERA_GRAB_LATEST, // 获取最新帧，丢弃旧帧
// };

// // 摄像头初始化函数 - 参考正常程序的配置
// static esp_err_t init_camera(void)
// {
//     if (camera_initialized)
//     {
//         ESP_LOGI(TAG, "Camera already initialized");
//         return ESP_OK;
//     }

//     ESP_LOGI(TAG, "Initializing camera with 24MHz onboard crystal");
//     ESP_LOGI(TAG, "Pin configuration: D0=%d, D7=%d, PCLK=%d, VSYNC=%d",
//              CAM_PIN_D0, CAM_PIN_D7, CAM_PIN_PCLK, CAM_PIN_VSYNC);

//     esp_err_t err = esp_camera_init(&camera_config);
//     if (err != ESP_OK)
//     {
//         ESP_LOGE(TAG, "Camera init failed with error 0x%x", err);
//         return err;
//     }

//     ESP_LOGI(TAG, "Camera Init OK");

//     // 获取摄像头传感器信息并进行24MHz晶振优化
//     sensor_t *s = esp_camera_sensor_get();
//     if (s)
//     {
//         ESP_LOGI(TAG, "Camera sensor detected: ID=0x%02X", s->id.PID);

//         // OV5640针对24MHz晶振的特殊配置 - 完全参考正常程序
//         if (s->id.PID == OV5640_PID)
//         {
//             ESP_LOGI(TAG, "Configuring OV5640 for 24MHz crystal and QVGA");

//             // 设置帧大小为QVGA
//             s->set_framesize(s, FRAMESIZE_QVGA);

//             // 设置质量
//             s->set_quality(s, 10);

//             // PLL控制寄存器 - 完全照搬参考程序
//             s->set_reg(s, 0x3037, 0xff, 0x03); // PLL root divider = 4
//             s->set_reg(s, 0x3036, 0xff, 0x69); // PLL multiplier = 105
//             s->set_reg(s, 0x3035, 0xff, 0x21); // PLL pre-divider = 2
//             s->set_reg(s, 0x3034, 0xff, 0x1a); // PLL charge pump control

//             // 系统时钟分频器 - 参考程序配置
//             s->set_reg(s, 0x3108, 0xff, 0x01); // PCLK root divider
//             s->set_reg(s, 0x3824, 0xff, 0x04); // 增加PCLK分频

//             // QVGA窗口设置 - 参考程序配置
//             s->set_reg(s, 0x3800, 0xff, 0x00); // HS[11:8]
//             s->set_reg(s, 0x3801, 0xff, 0x00); // HS[7:0]
//             s->set_reg(s, 0x3802, 0xff, 0x00); // VS[11:8]
//             s->set_reg(s, 0x3803, 0xff, 0x00); // VS[7:0]
//             s->set_reg(s, 0x3804, 0xff, 0x0a); // HW[11:8]
//             s->set_reg(s, 0x3805, 0xff, 0x3f); // HW[7:0] = 2623
//             s->set_reg(s, 0x3806, 0xff, 0x07); // VH[11:8]
//             s->set_reg(s, 0x3807, 0xff, 0x9f); // VH[7:0] = 1951

//             // 输出大小设置为QVGA (320x240) - 参考程序配置
//             s->set_reg(s, 0x3808, 0xff, 0x01); // DVP output horizontal width[11:8]
//             s->set_reg(s, 0x3809, 0xff, 0x40); // DVP output horizontal width[7:0] = 320
//             s->set_reg(s, 0x380a, 0xff, 0x00); // DVP output vertical height[11:8]
//             s->set_reg(s, 0x380b, 0xff, 0xf0); // DVP output vertical height[7:0] = 240

//             // 帧率控制 - 参考程序配置
//             s->set_reg(s, 0x380e, 0xff, 0x07); // VTS[15:8]
//             s->set_reg(s, 0x380f, 0xff, 0xd0); // VTS[7:0] = 2000行

//             s->set_reg(s, 0x380c, 0xff, 0x09); // HTS[15:8]
//             s->set_reg(s, 0x380d, 0xff, 0xc4); // HTS[7:0] = 2500像素

//             // ISP控制 - 参考程序配置
//             s->set_reg(s, 0x5001, 0xff, 0xa3); // ISP control

//             // 等待配置生效
//             vTaskDelay(pdMS_TO_TICKS(300));

//             ESP_LOGI(TAG, "OV5640 QVGA 24MHz crystal configuration applied");
//         }
//     }

//     camera_initialized = true;
//     ESP_LOGI(TAG, "Camera initialized successfully");

//     return ESP_OK;
// }

// // 摄像头数据处理任务 - 结合参考程序的缩放处理
// static void camera_display_task(void *pvParameter)
// {
//     camera_fb_t *fb = NULL;
//     uint32_t frame_count = 0;
//     uint32_t overflow_count = 0;

//     ESP_LOGI(TAG, "Camera display task started for 24MHz crystal camera");

//     // 分配缩放缓冲区 - 参考正常程序的处理方式
//     if (!scaled_buffer)
//     {
//         scaled_buffer = (uint16_t *)heap_caps_malloc(EXAMPLE_LCD_H_RES * EXAMPLE_LCD_V_RES * 2, MALLOC_CAP_DMA);
//         if (!scaled_buffer)
//         {
//             ESP_LOGE(TAG, "Failed to allocate scaled buffer");
//             camera_task_handle = NULL;
//             vTaskDelete(NULL);
//             return;
//         }
//         ESP_LOGI(TAG, "Scaled buffer allocated successfully");
//     }

//     while (camera_running)
//     {
//         fb = esp_camera_fb_get();
//         if (!fb)
//         {
//             ESP_LOGW(TAG, "Camera capture failed - frame buffer overflow");
//             overflow_count++;

//             // 参考程序的延时策略
//             if (overflow_count > 5)
//             {
//                 vTaskDelay(pdMS_TO_TICKS(200));
//                 overflow_count = 0;
//             }
//             else if (overflow_count > 2)
//             {
//                 vTaskDelay(pdMS_TO_TICKS(100));
//             }
//             else
//             {
//                 vTaskDelay(pdMS_TO_TICKS(80));
//             }
//             continue;
//         }

//         if (fb->format != PIXFORMAT_RGB565)
//         {
//             ESP_LOGE(TAG, "Camera format not RGB565");
//             esp_camera_fb_return(fb);
//             vTaskDelay(pdMS_TO_TICKS(100));
//             continue;
//         }

//         // 成功获取帧，重置溢出计数
//         overflow_count = 0;

//         // 验证帧缓冲数据
//         if (fb->len == 0 || fb->buf == NULL)
//         {
//             ESP_LOGW(TAG, "Invalid frame buffer");
//             esp_camera_fb_return(fb);
//             vTaskDelay(pdMS_TO_TICKS(50));
//             continue;
//         }

//         _lock_acquire(&lvgl_api_lock);

//         if (camera_img != NULL)
//         {
//             // 执行缩放处理 - 参考正常程序的缩放算法
//             // QVGA(320x240) -> LCD(135x240)
//             int src_width = fb->width;              // 320
//             int src_height = fb->height;            // 240
//             int display_width = EXAMPLE_LCD_H_RES;  // 135
//             int display_height = EXAMPLE_LCD_V_RES; // 240

//             uint16_t *src_pixels = (uint16_t *)fb->buf;
//             float x_ratio = (float)src_width / (float)display_width;   // 320/135 ≈ 2.37
//             float y_ratio = (float)src_height / (float)display_height; // 240/240 = 1.0

//             // for (int y = 0; y < display_height; y++)
//             // {
//             //     for (int x = 0; x < display_width; x++)
//             //     {
//             //         int src_x = (int)(x * x_ratio);
//             //         int src_y = (int)(y * y_ratio);

//             //         // 边界检查
//             //         if (src_x >= src_width)
//             //             src_x = src_width - 1;
//             //         if (src_y >= src_height)
//             //             src_y = src_height - 1;

//             //         uint16_t pixel = src_pixels[src_y * src_width + src_x];

//             //         // 因为Invert模式显示相对正确，所以对摄像头数据进行反转
//             //         uint16_t inverted_pixel = ~pixel;

//             //         // 然后可能还需要RGB→BGR转换
//             //         uint16_t r = (inverted_pixel >> 11) & 0x1F;
//             //         uint16_t g = (inverted_pixel >> 5) & 0x3F;
//             //         uint16_t b = inverted_pixel & 0x1F;
//             //         uint16_t final_pixel = (b << 11) | (g << 5) | r;

//             //         scaled_buffer[y * display_width + x] = final_pixel;
//             //     }
//             // }
//             // 执行最近邻缩放，考虑LVGL的字节序处理
//             for (int y = 0; y < display_height; y++)
//             {
//                 for (int x = 0; x < display_width; x++)
//                 {
//                     int src_x = (int)(x * x_ratio);
//                     int src_y = (int)(y * y_ratio);

//                     // 边界检查
//                     if (src_x >= src_width)
//                         src_x = src_width - 1;
//                     if (src_y >= src_height)
//                         src_y = src_height - 1;

//                     uint16_t pixel = src_pixels[src_y * src_width + src_x];

//                     // 关键修复：预补偿LVGL的lv_draw_sw_rgb565_swap处理
//                     // 因为LVGL会在flush时进行字节序交换，我们需要预先进行相反操作

//                     // 第一步：字节序预处理（补偿LVGL的swap）
//                     uint16_t pre_swapped = ((pixel & 0xFF) << 8) | ((pixel & 0xFF00) >> 8);

//                     // 第二步：基于测试结果的Invert处理
//                     uint16_t inverted_pixel = ~pre_swapped;

//                     // 第三步：RGB→BGR转换（匹配LCD_RGB_ENDIAN_BGR配置）
//                     uint16_t r = (inverted_pixel >> 11) & 0x1F;
//                     uint16_t g = (inverted_pixel >> 5) & 0x3F;
//                     uint16_t b = inverted_pixel & 0x1F;
//                     uint16_t final_pixel = (b << 11) | (g << 5) | r;

//                     scaled_buffer[y * display_width + x] = final_pixel;
//                 }
//             }
//             // // 执行最近邻缩放 - 完全参考正常程序算法
//             // for (int y = 0; y < display_height; y++) {
//             //     for (int x = 0; x < display_width; x++) {
//             //         int src_x = (int)(x * x_ratio);
//             //         int src_y = (int)(y * y_ratio);

//             //         // 边界检查
//             //         if (src_x >= src_width) src_x = src_width - 1;
//             //         if (src_y >= src_height) src_y = src_height - 1;

//             //         // 复制像素 - 不做字节序转换，参考程序没有这个处理
//             //         uint16_t pixel = src_pixels[src_y * src_width + src_x];
//             //         scaled_buffer[y * display_width + x] = pixel;
//             //     }
//             // }

//             // 设置LVGL图像描述符，使用缩放后的数据
//             camera_img_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
//             camera_img_dsc.header.w = display_width;
//             camera_img_dsc.header.h = display_height;
//             camera_img_dsc.data_size = display_width * display_height * 2;
//             camera_img_dsc.data = (const uint8_t *)scaled_buffer;

//             lv_img_set_src(camera_img, &camera_img_dsc);
//             lv_obj_invalidate(camera_img);
//         }

//         _lock_release(&lvgl_api_lock);

//         esp_camera_fb_return(fb);
//         frame_count++;

//         // 参考程序的帧率控制
//         vTaskDelay(pdMS_TO_TICKS(120)); // 120ms ≈ 8fps
//     }

//     ESP_LOGI(TAG, "Camera display task ended");
//     camera_task_handle = NULL;
//     vTaskDelete(NULL);
// }

// // 启动摄像头预览
// esp_err_t start_camera_preview(lv_obj_t *img_obj)
// {
//     if (!camera_initialized)
//     {
//         esp_err_t err = init_camera();
//         if (err != ESP_OK)
//         {
//             return err;
//         }
//     }

//     camera_img = img_obj;

//     if (!camera_running)
//     {
//         camera_running = true;

//         BaseType_t ret = xTaskCreate(
//             camera_display_task,
//             "camera_display",
//             2 * 4096, // 参考程序的堆栈大小
//             NULL,
//             5,
//             &camera_task_handle);

//         if (ret != pdTRUE)
//         {
//             ESP_LOGE(TAG, "Failed to create camera task");
//             camera_running = false;
//             camera_img = NULL;
//             return ESP_FAIL;
//         }

//         ESP_LOGI(TAG, "Camera preview started");
//     }

//     return ESP_OK;
// }

// // 停止摄像头预览
// void stop_camera_preview(void)
// {
//     if (camera_running)
//     {
//         camera_running = false;
//         camera_img = NULL;

//         while (camera_task_handle != NULL)
//         {
//             vTaskDelay(pdMS_TO_TICKS(10));
//         }

//         ESP_LOGI(TAG, "Camera preview stopped");
//     }
// }

// // 按键任务
// static void button_task(void *pvParameter)
// {
//     gpio_config_t io_conf = {
//         .pin_bit_mask = (1ULL << BUTTON_UP_PIN) | (1ULL << BUTTON_DOWN_PIN) | (1ULL << BUTTON_CONFIRM_PIN),
//         .mode = GPIO_MODE_INPUT,
//         .pull_up_en = GPIO_PULLUP_ENABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     ESP_ERROR_CHECK(gpio_config(&io_conf));

//     ESP_LOGI(TAG, "Button task started. Waiting for input...");

//     bool last_up = true, last_down = true, last_confirm = true;

//     while (1)
//     {
//         bool curr_up = gpio_get_level(BUTTON_UP_PIN);
//         bool curr_down = gpio_get_level(BUTTON_DOWN_PIN);
//         bool curr_confirm = gpio_get_level(BUTTON_CONFIRM_PIN);

//         if (last_up && !curr_up)
//         {
//             ESP_LOGI(TAG, "UP button pressed");
//             _lock_acquire(&lvgl_api_lock);
//             ui_handle_button_up();
//             _lock_release(&lvgl_api_lock);
//             vTaskDelay(pdMS_TO_TICKS(200));
//         }

//         if (last_down && !curr_down)
//         {
//             ESP_LOGI(TAG, "DOWN button pressed");
//             _lock_acquire(&lvgl_api_lock);
//             ui_handle_button_down();
//             _lock_release(&lvgl_api_lock);
//             vTaskDelay(pdMS_TO_TICKS(200));
//         }

//         if (last_confirm && !curr_confirm)
//         {
//             ESP_LOGI(TAG, "CONFIRM button pressed");
//             _lock_acquire(&lvgl_api_lock);
//             ui_handle_button_confirm();
//             _lock_release(&lvgl_api_lock);
//             vTaskDelay(pdMS_TO_TICKS(200));
//         }

//         last_up = curr_up;
//         last_down = curr_down;
//         last_confirm = curr_confirm;

//         vTaskDelay(pdMS_TO_TICKS(20));
//     }
// }

// // LVGL相关函数
// static bool example_notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
// {
//     lv_display_t *disp = (lv_display_t *)user_ctx;
//     lv_display_flush_ready(disp);
//     return false;
// }

// static void example_lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
// {
//     esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
//     int offsetx1 = area->x1;
//     int offsetx2 = area->x2;
//     int offsety1 = area->y1;
//     int offsety2 = area->y2;
//     lv_draw_sw_rgb565_swap(px_map, (offsetx2 + 1 - offsetx1) * (offsety2 + 1 - offsety1));
//     esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, px_map);
// }

// static void example_increase_lvgl_tick(void *arg)
// {
//     lv_tick_inc(EXAMPLE_LVGL_TICK_PERIOD_MS);
// }

// static void example_lvgl_port_task(void *arg)
// {
//     ESP_LOGI(TAG, "Starting LVGL task");
//     uint32_t time_till_next_ms = 0;
//     while (1)
//     {
//         _lock_acquire(&lvgl_api_lock);
//         time_till_next_ms = lv_timer_handler();
//         _lock_release(&lvgl_api_lock);
//         time_till_next_ms = MAX(time_till_next_ms, EXAMPLE_LVGL_TASK_MIN_DELAY_MS);
//         time_till_next_ms = MIN(time_till_next_ms, EXAMPLE_LVGL_TASK_MAX_DELAY_MS);
//         usleep(1000 * time_till_next_ms);
//     }
// }



// void app_main(void)
// {
//     ESP_LOGI(TAG, "Turn off LCD backlight");
//     gpio_config_t bk_gpio_config = {
//         .mode = GPIO_MODE_OUTPUT,
//         .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_BK_LIGHT};
//     ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

//     ESP_LOGI(TAG, "Initialize SPI bus");
//     spi_bus_config_t buscfg = {
//         .sclk_io_num = EXAMPLE_PIN_NUM_SCLK,
//         .mosi_io_num = EXAMPLE_PIN_NUM_MOSI,
//         .miso_io_num = -1,
//         .quadwp_io_num = -1,
//         .quadhd_io_num = -1,
//         .max_transfer_sz = EXAMPLE_LCD_H_RES * 80 * sizeof(uint16_t),
//     };
//     ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

//     ESP_LOGI(TAG, "Install panel IO");
//     esp_lcd_panel_io_handle_t io_handle = NULL;
//     esp_lcd_panel_io_spi_config_t io_config = {
//         .dc_gpio_num = EXAMPLE_PIN_NUM_LCD_DC,
//         .cs_gpio_num = EXAMPLE_PIN_NUM_LCD_CS,
//         .pclk_hz = EXAMPLE_LCD_PIXEL_CLOCK_HZ,
//         .lcd_cmd_bits = EXAMPLE_LCD_CMD_BITS,
//         .lcd_param_bits = EXAMPLE_LCD_PARAM_BITS,
//         .spi_mode = 0,
//         .trans_queue_depth = 10,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

//     esp_lcd_panel_handle_t panel_handle = NULL;
//     esp_lcd_panel_dev_config_t panel_config = {
//         .reset_gpio_num = EXAMPLE_PIN_NUM_LCD_RST,
//         .rgb_ele_order = LCD_RGB_ENDIAN_BGR,
//         .bits_per_pixel = 16,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));

//     ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
//     ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

//     ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel_handle, x_offset, y_offset));
//     ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

//     ESP_LOGI(TAG, "Turn on LCD backlight");
//     gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_ON_LEVEL);

//     ESP_LOGI(TAG, "Initialize LVGL library");
//     lv_init();

//     lv_display_t *display = lv_display_create(EXAMPLE_LCD_H_RES, EXAMPLE_LCD_V_RES);

//     size_t draw_buffer_sz = EXAMPLE_LCD_H_RES * EXAMPLE_LVGL_DRAW_BUF_LINES * sizeof(lv_color16_t);

//     void *buf1 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
//     assert(buf1);
//     void *buf2 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
//     assert(buf2);

//     lv_display_set_buffers(display, buf1, buf2, draw_buffer_sz, LV_DISPLAY_RENDER_MODE_PARTIAL);
//     lv_display_set_user_data(display, panel_handle);
//     lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
//     lv_display_set_flush_cb(display, example_lvgl_flush_cb);

//     ESP_LOGI(TAG, "Install LVGL tick timer");
//     const esp_timer_create_args_t lvgl_tick_timer_args = {
//         .callback = &example_increase_lvgl_tick,
//         .name = "lvgl_tick"};
//     esp_timer_handle_t lvgl_tick_timer = NULL;
//     ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
//     ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, EXAMPLE_LVGL_TICK_PERIOD_MS * 1000));

//     ESP_LOGI(TAG, "Register io panel event callback for LVGL flush ready notification");
//     const esp_lcd_panel_io_callbacks_t cbs = {
//         .on_color_trans_done = example_notify_lvgl_flush_ready,
//     };
//     ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io_handle, &cbs, display));

//     ESP_LOGI(TAG, "Create LVGL task");
//     xTaskCreate(example_lvgl_port_task, "LVGL", EXAMPLE_LVGL_TASK_STACK_SIZE, NULL, EXAMPLE_LVGL_TASK_PRIORITY, NULL);

//     vTaskDelay(pdMS_TO_TICKS(100));

//     ESP_LOGI(TAG, "Initialize UI");
//     _lock_acquire(&lvgl_api_lock);
//     ui_init();
//     _lock_release(&lvgl_api_lock);

//     ESP_LOGI(TAG, "Create button task");
//     xTaskCreate(button_task, "button_task", 4096, NULL, 10, NULL);
// }







#include <stdio.h>
#include <unistd.h>
#include <sys/lock.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "lvgl.h"
#include "esp_camera.h"
#include "lvgl_ui.h"



#define BUTTON_UP_PIN GPIO_NUM_38
#define BUTTON_DOWN_PIN GPIO_NUM_39
#define BUTTON_CONFIRM_PIN GPIO_NUM_40

static const char *TAG = "main";

// Using SPI2 in the example
#define LCD_HOST SPI2_HOST

// LCD配置
#define EXAMPLE_LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)
#define EXAMPLE_LCD_BK_LIGHT_ON_LEVEL 1
#define EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL

// #define EXAMPLE_PIN_NUM_SCLK 39
// #define EXAMPLE_PIN_NUM_MOSI 40
// #define EXAMPLE_PIN_NUM_LCD_RST 41
// #define EXAMPLE_PIN_NUM_LCD_DC 42
// #define EXAMPLE_PIN_NUM_LCD_CS 45
// #define EXAMPLE_PIN_NUM_BK_LIGHT 47

#define EXAMPLE_PIN_NUM_SCLK 43
#define EXAMPLE_PIN_NUM_MOSI 44
#define EXAMPLE_PIN_NUM_LCD_RST 48
#define EXAMPLE_PIN_NUM_LCD_DC 47
#define EXAMPLE_PIN_NUM_LCD_CS 21

#define CAM_PIN_PWDN -1 // Power Down引脚
#define CAM_PIN_RESET 14 // Reset引脚
#define CAM_PIN_XCLK 15 // 不使用外部时钟，摄像头有24MHz自带晶振
#define CAM_PIN_SIOD 4  // SCCB (I2C) SDA
#define CAM_PIN_SIOC 5 // SCCB (I2C) SCL

#define CAM_PIN_D7 16    // DVP Data 7
#define CAM_PIN_D6 17   // DVP Data 6
#define CAM_PIN_D5 18   // DVP Data 5
#define CAM_PIN_D4 12   // DVP Data 4
#define CAM_PIN_D3 10   // DVP Data 3
#define CAM_PIN_D2 8   // DVP Data 2
#define CAM_PIN_D1 9   // DVP Data 1
#define CAM_PIN_D0 11   // DVP Data 0
#define CAM_PIN_VSYNC 6 // VSYNC
#define CAM_PIN_HREF 7  // HREF
#define CAM_PIN_PCLK 13  // PCLK


#define EXAMPLE_LCD_H_RES 135
#define EXAMPLE_LCD_V_RES 240

int x_offset = 52;
int y_offset = 40;

#define EXAMPLE_LCD_CMD_BITS 8
#define EXAMPLE_LCD_PARAM_BITS 8

#define EXAMPLE_LVGL_DRAW_BUF_LINES 20
#define EXAMPLE_LVGL_TICK_PERIOD_MS 2
#define EXAMPLE_LVGL_TASK_MAX_DELAY_MS 500
#define EXAMPLE_LVGL_TASK_MIN_DELAY_MS 1000 / CONFIG_FREERTOS_HZ
#define EXAMPLE_LVGL_TASK_STACK_SIZE (8 * 1024)
#define EXAMPLE_LVGL_TASK_PRIORITY 2

// CAMERA引脚定义 - 使用参考程序的配置
// #define CAM_PIN_PWDN -1 // Power Down引脚
// #define CAM_PIN_RESET 4 // Reset引脚
// #define CAM_PIN_XCLK -1 // 不使用外部时钟，摄像头有24MHz自带晶振
// #define CAM_PIN_SIOD 2  // SCCB (I2C) SDA
// #define CAM_PIN_SIOC 1  // SCCB (I2C) SCL

// #define CAM_PIN_D7 9    // DVP Data 7
// #define CAM_PIN_D6 10   // DVP Data 6
// #define CAM_PIN_D5 11   // DVP Data 5
// #define CAM_PIN_D4 12   // DVP Data 4
// #define CAM_PIN_D3 14   // DVP Data 3
// #define CAM_PIN_D2 13   // DVP Data 2
// #define CAM_PIN_D1 16   // DVP Data 1
// #define CAM_PIN_D0 15   // DVP Data 0
// #define CAM_PIN_VSYNC 6 // VSYNC
// #define CAM_PIN_HREF 7  // HREF
// #define CAM_PIN_PCLK 8  // PCLK

// 全局变量声明
static bool camera_initialized = false;
static bool camera_running = false;
static TaskHandle_t camera_task_handle = NULL;
static lv_obj_t *camera_img = NULL;
static lv_img_dsc_t camera_img_dsc;
static uint16_t *scaled_buffer = NULL; // 缩放缓冲区

// LVGL库不是线程安全的，使用互斥锁保护
static _lock_t lvgl_api_lock;

// 摄像头配置 - 完全参考正常显示程序的配置
static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK, // -1表示使用摄像头自带晶振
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

    // 关键修改：完全使用参考程序的配置
    .xclk_freq_hz = 10000000, // 24MHz匹配晶振
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_RGB565,
    .frame_size = FRAMESIZE_QVGA, // 改为QVGA (320x240)
    .jpeg_quality = 12,
    .fb_count = 2,
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_LATEST, // 获取最新帧，丢弃旧帧
};

// 摄像头初始化函数 - 参考正常程序的配置
static esp_err_t init_camera(void)
{
    if (camera_initialized)
    {
        ESP_LOGI(TAG, "Camera already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing camera with 24MHz onboard crystal");
    ESP_LOGI(TAG, "Pin configuration: D0=%d, D7=%d, PCLK=%d, VSYNC=%d",
             CAM_PIN_D0, CAM_PIN_D7, CAM_PIN_PCLK, CAM_PIN_VSYNC);

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Camera init failed with error 0x%x", err);
        return err;
    }

    ESP_LOGI(TAG, "Camera Init OK");

    // 获取摄像头传感器信息并进行24MHz晶振优化
    sensor_t *s = esp_camera_sensor_get();
    if (s)
    {
        ESP_LOGI(TAG, "Camera sensor detected: ID=0x%02X", s->id.PID);

        // OV5640针对24MHz晶振的特殊配置 - 完全参考正常程序
        if (s->id.PID == OV5640_PID)
        {
            ESP_LOGI(TAG, "Configuring OV5640 for 24MHz crystal and QVGA");

            // 设置帧大小为QVGA
            s->set_framesize(s, FRAMESIZE_QVGA);

            // 设置质量
            s->set_quality(s, 10);

            // PLL控制寄存器 - 完全照搬参考程序
            s->set_reg(s, 0x3037, 0xff, 0x03); // PLL root divider = 4
            s->set_reg(s, 0x3036, 0xff, 0x69); // PLL multiplier = 105
            s->set_reg(s, 0x3035, 0xff, 0x21); // PLL pre-divider = 2
            s->set_reg(s, 0x3034, 0xff, 0x1a); // PLL charge pump control

            // 系统时钟分频器 - 参考程序配置
            s->set_reg(s, 0x3108, 0xff, 0x01); // PCLK root divider
            s->set_reg(s, 0x3824, 0xff, 0x04); // 增加PCLK分频

            // QVGA窗口设置 - 参考程序配置
            s->set_reg(s, 0x3800, 0xff, 0x00); // HS[11:8]
            s->set_reg(s, 0x3801, 0xff, 0x00); // HS[7:0]
            s->set_reg(s, 0x3802, 0xff, 0x00); // VS[11:8]
            s->set_reg(s, 0x3803, 0xff, 0x00); // VS[7:0]
            s->set_reg(s, 0x3804, 0xff, 0x0a); // HW[11:8]
            s->set_reg(s, 0x3805, 0xff, 0x3f); // HW[7:0] = 2623
            s->set_reg(s, 0x3806, 0xff, 0x07); // VH[11:8]
            s->set_reg(s, 0x3807, 0xff, 0x9f); // VH[7:0] = 1951

            // 输出大小设置为QVGA (320x240) - 参考程序配置
            s->set_reg(s, 0x3808, 0xff, 0x01); // DVP output horizontal width[11:8]
            s->set_reg(s, 0x3809, 0xff, 0x40); // DVP output horizontal width[7:0] = 320
            s->set_reg(s, 0x380a, 0xff, 0x00); // DVP output vertical height[11:8]
            s->set_reg(s, 0x380b, 0xff, 0xf0); // DVP output vertical height[7:0] = 240

            // 帧率控制 - 参考程序配置
            s->set_reg(s, 0x380e, 0xff, 0x07); // VTS[15:8]
            s->set_reg(s, 0x380f, 0xff, 0xd0); // VTS[7:0] = 2000行

            s->set_reg(s, 0x380c, 0xff, 0x09); // HTS[15:8]
            s->set_reg(s, 0x380d, 0xff, 0xc4); // HTS[7:0] = 2500像素

            // ISP控制 - 参考程序配置
            s->set_reg(s, 0x5001, 0xff, 0xa3); // ISP control

            // 等待配置生效
            vTaskDelay(pdMS_TO_TICKS(300));

            ESP_LOGI(TAG, "OV5640 QVGA 24MHz crystal configuration applied");
        }
    }

    camera_initialized = true;
    ESP_LOGI(TAG, "Camera initialized successfully");

    return ESP_OK;
}

// 拍照功能实现
esp_err_t take_photo(void)
{
    if (!camera_initialized) {
        ESP_LOGE(TAG, "Camera not initialized");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Taking photo...");
    
    // 获取摄像头帧缓冲
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "Camera capture failed");
        return ESP_FAIL;
    }

    // 打印像素数据信息
    ESP_LOGI(TAG, "Photo captured successfully!");
    ESP_LOGI(TAG, "=== Photo Information ===");
    ESP_LOGI(TAG, "Width: %d pixels", fb->width);
    ESP_LOGI(TAG, "Height: %d pixels", fb->height);
    ESP_LOGI(TAG, "Pixel format: %s", (fb->format == PIXFORMAT_RGB565) ? "RGB565" : "Other");
    ESP_LOGI(TAG, "Data size: %zu bytes", fb->len);
    ESP_LOGI(TAG, "Total pixels: %d", fb->width * fb->height);
    ESP_LOGI(TAG, "Bytes per pixel: %.2f", (float)fb->len / (fb->width * fb->height));
    ESP_LOGI(TAG, "Memory location: %s", (fb->buf >= (uint8_t*)0x3F800000) ? "PSRAM" : "Internal RAM");
    
    // 打印前16个字节的像素数据作为示例
    ESP_LOGI(TAG, "=== First 16 bytes of pixel data ===");
    for (int i = 0; i < 16 && i < fb->len; i += 2) {
        uint16_t pixel = ((uint16_t*)fb->buf)[i/2];
        ESP_LOGI(TAG, "Pixel[%d]: 0x%04X (R:%d G:%d B:%d)", 
                 i/2, pixel,
                 (pixel >> 11) & 0x1F,  // Red (5 bits)
                 (pixel >> 5) & 0x3F,   // Green (6 bits)
                 pixel & 0x1F);         // Blue (5 bits)
    }
    
    ESP_LOGI(TAG, "=========================");

    // 释放帧缓冲
    esp_camera_fb_return(fb);
    
    ESP_LOGI(TAG, "Photo data captured and released");
    return ESP_OK;
}

// 摄像头数据处理任务 - 结合参考程序的缩放处理
static void camera_display_task(void *pvParameter)
{
    camera_fb_t *fb = NULL;
    uint32_t frame_count = 0;
    uint32_t overflow_count = 0;

    ESP_LOGI(TAG, "Camera display task started for 24MHz crystal camera");

    // 分配缩放缓冲区 - 参考正常程序的处理方式
    if (!scaled_buffer)
    {
        scaled_buffer = (uint16_t *)heap_caps_malloc(EXAMPLE_LCD_H_RES * EXAMPLE_LCD_V_RES * 2, MALLOC_CAP_DMA);
        if (!scaled_buffer)
        {
            ESP_LOGE(TAG, "Failed to allocate scaled buffer");
            camera_task_handle = NULL;
            vTaskDelete(NULL);
            return;
        }
        ESP_LOGI(TAG, "Scaled buffer allocated successfully");
    }

    while (camera_running)
    {
        fb = esp_camera_fb_get();
        if (!fb)
        {
            ESP_LOGW(TAG, "Camera capture failed - frame buffer overflow");
            overflow_count++;

            // 参考程序的延时策略
            if (overflow_count > 5)
            {
                vTaskDelay(pdMS_TO_TICKS(200));
                overflow_count = 0;
            }
            else if (overflow_count > 2)
            {
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            else
            {
                vTaskDelay(pdMS_TO_TICKS(80));
            }
            continue;
        }

        if (fb->format != PIXFORMAT_RGB565)
        {
            ESP_LOGE(TAG, "Camera format not RGB565");
            esp_camera_fb_return(fb);
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // 成功获取帧，重置溢出计数
        overflow_count = 0;

        // 验证帧缓冲数据
        if (fb->len == 0 || fb->buf == NULL)
        {
            ESP_LOGW(TAG, "Invalid frame buffer");
            esp_camera_fb_return(fb);
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        _lock_acquire(&lvgl_api_lock);

        if (camera_img != NULL)
        {
            // 执行缩放处理 - 参考正常程序的缩放算法
            // QVGA(320x240) -> LCD(135x240)
            int src_width = fb->width;              // 320
            int src_height = fb->height;            // 240
            int display_width = EXAMPLE_LCD_H_RES;  // 135
            int display_height = EXAMPLE_LCD_V_RES; // 240

            uint16_t *src_pixels = (uint16_t *)fb->buf;
            float x_ratio = (float)src_width / (float)display_width;   // 320/135 ≈ 2.37
            float y_ratio = (float)src_height / (float)display_height; // 240/240 = 1.0

            // for (int y = 0; y < display_height; y++)
            // {
            //     for (int x = 0; x < display_width; x++)
            //     {
            //         int src_x = (int)(x * x_ratio);
            //         int src_y = (int)(y * y_ratio);

            //         // 边界检查
            //         if (src_x >= src_width)
            //             src_x = src_width - 1;
            //         if (src_y >= src_height)
            //             src_y = src_height - 1;

            //         uint16_t pixel = src_pixels[src_y * src_width + src_x];

            //         // 因为Invert模式显示相对正确，所以对摄像头数据进行反转
            //         uint16_t inverted_pixel = ~pixel;

            //         // 然后可能还需要RGB→BGR转换
            //         uint16_t r = (inverted_pixel >> 11) & 0x1F;
            //         uint16_t g = (inverted_pixel >> 5) & 0x3F;
            //         uint16_t b = inverted_pixel & 0x1F;
            //         uint16_t final_pixel = (b << 11) | (g << 5) | r;

            //         scaled_buffer[y * display_width + x] = final_pixel;
            //     }
            // }
            // 执行最近邻缩放，考虑LVGL的字节序处理
            for (int y = 0; y < display_height; y++)
            {
                for (int x = 0; x < display_width; x++)
                {
                    int src_x = (int)(x * x_ratio);
                    int src_y = (int)(y * y_ratio);

                    // 边界检查
                    if (src_x >= src_width)
                        src_x = src_width - 1;
                    if (src_y >= src_height)
                        src_y = src_height - 1;

                    uint16_t pixel = src_pixels[src_y * src_width + src_x];

                    // 关键修复：预补偿LVGL的lv_draw_sw_rgb565_swap处理
                    // 因为LVGL会在flush时进行字节序交换，我们需要预先进行相反操作

                    // 第一步：字节序预处理（补偿LVGL的swap）
                    uint16_t pre_swapped = ((pixel & 0xFF) << 8) | ((pixel & 0xFF00) >> 8);

                    // 第二步：基于测试结果的Invert处理
                    uint16_t inverted_pixel = ~pre_swapped;

                    // 第三步：RGB→BGR转换（匹配LCD_RGB_ENDIAN_BGR配置）
                    uint16_t r = (inverted_pixel >> 11) & 0x1F;
                    uint16_t g = (inverted_pixel >> 5) & 0x3F;
                    uint16_t b = inverted_pixel & 0x1F;
                    uint16_t final_pixel = (b << 11) | (g << 5) | r;

                    scaled_buffer[y * display_width + x] = final_pixel;
                }
            }
            // // 执行最近邻缩放 - 完全参考正常程序算法
            // for (int y = 0; y < display_height; y++) {
            //     for (int x = 0; x < display_width; x++) {
            //         int src_x = (int)(x * x_ratio);
            //         int src_y = (int)(y * y_ratio);

            //         // 边界检查
            //         if (src_x >= src_width) src_x = src_width - 1;
            //         if (src_y >= src_height) src_y = src_height - 1;

            //         // 复制像素 - 不做字节序转换，参考程序没有这个处理
            //         uint16_t pixel = src_pixels[src_y * src_width + src_x];
            //         scaled_buffer[y * display_width + x] = pixel;
            //     }
            // }

            // 设置LVGL图像描述符，使用缩放后的数据
            camera_img_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
            camera_img_dsc.header.w = display_width;
            camera_img_dsc.header.h = display_height;
            camera_img_dsc.data_size = display_width * display_height * 2;
            camera_img_dsc.data = (const uint8_t *)scaled_buffer;

            lv_img_set_src(camera_img, &camera_img_dsc);
            lv_obj_invalidate(camera_img);
        }

        _lock_release(&lvgl_api_lock);

        esp_camera_fb_return(fb);
        frame_count++;

        // 参考程序的帧率控制
        vTaskDelay(pdMS_TO_TICKS(120)); // 120ms ≈ 8fps
    }

    ESP_LOGI(TAG, "Camera display task ended");
    camera_task_handle = NULL;
    vTaskDelete(NULL);
}

// 启动摄像头预览
esp_err_t start_camera_preview(lv_obj_t *img_obj)
{
    if (!camera_initialized)
    {
        esp_err_t err = init_camera();
        if (err != ESP_OK)
        {
            return err;
        }
    }

    camera_img = img_obj;

    if (!camera_running)
    {
        camera_running = true;

        BaseType_t ret = xTaskCreate(
            camera_display_task,
            "camera_display",
            2 * 4096, // 参考程序的堆栈大小
            NULL,
            5,
            &camera_task_handle);

        if (ret != pdTRUE)
        {
            ESP_LOGE(TAG, "Failed to create camera task");
            camera_running = false;
            camera_img = NULL;
            return ESP_FAIL;
        }

        ESP_LOGI(TAG, "Camera preview started");
    }

    return ESP_OK;
}

// 停止摄像头预览
void stop_camera_preview(void)
{
    if (camera_running)
    {
        camera_running = false;
        camera_img = NULL;

        while (camera_task_handle != NULL)
        {
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        ESP_LOGI(TAG, "Camera preview stopped");
    }
}

// 按键任务
static void button_task(void *pvParameter)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_UP_PIN) | (1ULL << BUTTON_DOWN_PIN) | (1ULL << BUTTON_CONFIRM_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    ESP_LOGI(TAG, "Button task started. Waiting for input...");

    bool last_up = true, last_down = true, last_confirm = true;

    while (1)
    {
        bool curr_up = gpio_get_level(BUTTON_UP_PIN);
        bool curr_down = gpio_get_level(BUTTON_DOWN_PIN);
        bool curr_confirm = gpio_get_level(BUTTON_CONFIRM_PIN);

        if (last_up && !curr_up)
        {
            ESP_LOGI(TAG, "UP button pressed");
            _lock_acquire(&lvgl_api_lock);
            ui_handle_button_up();
            _lock_release(&lvgl_api_lock);
            vTaskDelay(pdMS_TO_TICKS(200));
        }

        if (last_down && !curr_down)
        {
            ESP_LOGI(TAG, "DOWN button pressed");
            _lock_acquire(&lvgl_api_lock);
            ui_handle_button_down();
            _lock_release(&lvgl_api_lock);
            vTaskDelay(pdMS_TO_TICKS(200));
        }

        if (last_confirm && !curr_confirm)
        {
            ESP_LOGI(TAG, "CONFIRM button pressed");
            _lock_acquire(&lvgl_api_lock);
            ui_handle_button_confirm();
            _lock_release(&lvgl_api_lock);
            vTaskDelay(pdMS_TO_TICKS(200));
        }

        last_up = curr_up;
        last_down = curr_down;
        last_confirm = curr_confirm;

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// LVGL相关函数
static bool example_notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    lv_display_t *disp = (lv_display_t *)user_ctx;
    lv_display_flush_ready(disp);
    return false;
}

static void example_lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
    int offsetx1 = area->x1;
    int offsetx2 = area->x2;
    int offsety1 = area->y1;
    int offsety2 = area->y2;
    lv_draw_sw_rgb565_swap(px_map, (offsetx2 + 1 - offsetx1) * (offsety2 + 1 - offsety1));
    esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, px_map);
}

static void example_increase_lvgl_tick(void *arg)
{
    lv_tick_inc(EXAMPLE_LVGL_TICK_PERIOD_MS);
}

static void example_lvgl_port_task(void *arg)
{
    ESP_LOGI(TAG, "Starting LVGL task");
    uint32_t time_till_next_ms = 0;
    while (1)
    {
        _lock_acquire(&lvgl_api_lock);
        time_till_next_ms = lv_timer_handler();
        _lock_release(&lvgl_api_lock);
        time_till_next_ms = MAX(time_till_next_ms, EXAMPLE_LVGL_TASK_MIN_DELAY_MS);
        time_till_next_ms = MIN(time_till_next_ms, EXAMPLE_LVGL_TASK_MAX_DELAY_MS);
        usleep(1000 * time_till_next_ms);
    }
}



void app_main(void)
{
    // ESP_LOGI(TAG, "Turn off LCD backlight");
    // gpio_config_t bk_gpio_config = {
    //     .mode = GPIO_MODE_OUTPUT,
    //     .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_BK_LIGHT};
    // ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

    ESP_LOGI(TAG, "Initialize SPI bus");
    spi_bus_config_t buscfg = {
        .sclk_io_num = EXAMPLE_PIN_NUM_SCLK,
        .mosi_io_num = EXAMPLE_PIN_NUM_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = EXAMPLE_LCD_H_RES * 80 * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    ESP_LOGI(TAG, "Install panel IO");
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = EXAMPLE_PIN_NUM_LCD_DC,
        .cs_gpio_num = EXAMPLE_PIN_NUM_LCD_CS,
        .pclk_hz = EXAMPLE_LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = EXAMPLE_LCD_CMD_BITS,
        .lcd_param_bits = EXAMPLE_LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = EXAMPLE_PIN_NUM_LCD_RST,
        .rgb_ele_order = LCD_RGB_ENDIAN_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel_handle, x_offset, y_offset));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

    // ESP_LOGI(TAG, "Turn on LCD backlight");
    // gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_ON_LEVEL);

    ESP_LOGI(TAG, "Initialize LVGL library");
    lv_init();

    lv_display_t *display = lv_display_create(EXAMPLE_LCD_H_RES, EXAMPLE_LCD_V_RES);

    size_t draw_buffer_sz = EXAMPLE_LCD_H_RES * EXAMPLE_LVGL_DRAW_BUF_LINES * sizeof(lv_color16_t);

    void *buf1 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
    assert(buf1);
    void *buf2 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
    assert(buf2);

    lv_display_set_buffers(display, buf1, buf2, draw_buffer_sz, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(display, panel_handle);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(display, example_lvgl_flush_cb);

    ESP_LOGI(TAG, "Install LVGL tick timer");
    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &example_increase_lvgl_tick,
        .name = "lvgl_tick"};
    esp_timer_handle_t lvgl_tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, EXAMPLE_LVGL_TICK_PERIOD_MS * 1000));

    ESP_LOGI(TAG, "Register io panel event callback for LVGL flush ready notification");
    const esp_lcd_panel_io_callbacks_t cbs = {
        .on_color_trans_done = example_notify_lvgl_flush_ready,
    };
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io_handle, &cbs, display));

    ESP_LOGI(TAG, "Create LVGL task");
    xTaskCreate(example_lvgl_port_task, "LVGL", EXAMPLE_LVGL_TASK_STACK_SIZE, NULL, EXAMPLE_LVGL_TASK_PRIORITY, NULL);

    vTaskDelay(pdMS_TO_TICKS(100));

    ESP_LOGI(TAG, "Initialize UI");
    _lock_acquire(&lvgl_api_lock);
    ui_init();
    _lock_release(&lvgl_api_lock);

    ESP_LOGI(TAG, "Create button task");
    xTaskCreate(button_task, "button_task", 4096, NULL, 10, NULL);
}