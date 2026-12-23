/*
 * SPDX-FileCopyrightText: 2021-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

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


// #define BUTTON_UP_PIN      GPIO_NUM_4
// #define BUTTON_DOWN_PIN    GPIO_NUM_5
// #define BUTTON_CONFIRM_PIN GPIO_NUM_6


// static const char *TAG = "example";

// // Using SPI2 in the example
// #define LCD_HOST  SPI2_HOST

// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// //////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// #define EXAMPLE_LCD_PIXEL_CLOCK_HZ     (20 * 1000 * 1000)
// #define EXAMPLE_LCD_BK_LIGHT_ON_LEVEL  1
// #define EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL

// // #define EXAMPLE_PIN_NUM_SCLK           12
// // #define EXAMPLE_PIN_NUM_MOSI            11 
// // // #define EXAMPLE_PIN_NUM_MISO           21
// // #define EXAMPLE_PIN_NUM_LCD_DC          8 
// // #define EXAMPLE_PIN_NUM_LCD_RST        9
// // #define EXAMPLE_PIN_NUM_LCD_CS         10
// // #define EXAMPLE_PIN_NUM_BK_LIGHT        7

// #define EXAMPLE_PIN_NUM_SCLK    39
// #define EXAMPLE_PIN_NUM_MOSI    40
// #define EXAMPLE_PIN_NUM_LCD_RST     41
// #define EXAMPLE_PIN_NUM_LCD_DC      42
// #define EXAMPLE_PIN_NUM_LCD_CS      45
// #define EXAMPLE_PIN_NUM_BK_LIGHT 47

// #define EXAMPLE_LCD_H_RES             135  // 确保这里是 240
// #define EXAMPLE_LCD_V_RES             240  // 确保这里是 135

// int x_offset = 52;
// int y_offset =40;
// // #define EXAMPLE_PIN_NUM_TOUCH_CS       15

// // The pixel number in horizontal and vertical
// // #if CONFIG_EXAMPLE_LCD_CONTROLLER_ILI9341
// // // #define EXAMPLE_LCD_H_RES              240
// // // #define EXAMPLE_LCD_V_RES              320
// // #elif CONFIG_EXAMPLE_LCD_CONTROLLER_GC9A01
// // #define EXAMPLE_LCD_H_RES              240
// // #define EXAMPLE_LCD_V_RES              240
// // #endif
// // Bit number used to represent command and parameter
// #define EXAMPLE_LCD_CMD_BITS           8
// #define EXAMPLE_LCD_PARAM_BITS         8

// #define EXAMPLE_LVGL_DRAW_BUF_LINES    20 // number of display lines in each draw buffer
// #define EXAMPLE_LVGL_TICK_PERIOD_MS    2
// #define EXAMPLE_LVGL_TASK_MAX_DELAY_MS 500
// #define EXAMPLE_LVGL_TASK_MIN_DELAY_MS 1000 / CONFIG_FREERTOS_HZ
// #define EXAMPLE_LVGL_TASK_STACK_SIZE   (8 * 1024)
// #define EXAMPLE_LVGL_TASK_PRIORITY     2

// // --- 添加这个新的任务函数 ---
// static void button_task(void *pvParameter)
// {
//     // 1. 配置GPIO
//     gpio_config_t io_conf = {
//         .pin_bit_mask = (1ULL << BUTTON_UP_PIN) | (1ULL << BUTTON_DOWN_PIN) | (1ULL << BUTTON_CONFIRM_PIN),
//         .mode = GPIO_MODE_INPUT,
//         .pull_up_en = GPIO_PULLUP_ENABLE, // 启用内部上拉电阻
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     gpio_config(&io_conf);

//     printf("Button task started. Waiting for input...\n");

//     // 2. 无限循环扫描按键
//     while (1) {
//         // 读取“向上”按钮
//         if (gpio_get_level(BUTTON_UP_PIN) == 0) { // 按下时电平为0
//             printf("UP button pressed\n");
//             handle_button_up();
//             vTaskDelay(pdMS_TO_TICKS(200)); // 软件消抖：按下后等待200ms
//         }

//         // 读取“向下”按钮
//         if (gpio_get_level(BUTTON_DOWN_PIN) == 0) {
//             printf("DOWN button pressed\n");
//             handle_button_down();
//             vTaskDelay(pdMS_TO_TICKS(200)); // 软件消抖
//         }

//         // 读取“确认”按钮
//         if (gpio_get_level(BUTTON_CONFIRM_PIN) == 0) {
//             printf("CONFIRM button pressed\n");
//             handle_button_confirm();
//             vTaskDelay(pdMS_TO_TICKS(200)); // 软件消抖
//         }

//         vTaskDelay(pdMS_TO_TICKS(20)); // 每20ms扫描一次
//     }
// }



// // LVGL library is not thread-safe, this example will call LVGL APIs from different tasks, so use a mutex to protect it
// static _lock_t lvgl_api_lock;

// extern void example_lvgl_demo_ui(lv_disp_t *disp);

// static bool example_notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
// {
//     lv_display_t *disp = (lv_display_t *)user_ctx;
//     lv_display_flush_ready(disp);
//     return false;
// }

// /* Rotate display and touch, when rotated screen in LVGL. Called when driver parameters are updated. */
// static void example_lvgl_port_update_callback(lv_display_t *disp)
// {
//     esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
//     lv_display_rotation_t rotation = lv_display_get_rotation(disp);

//     // switch (rotation) {
//     // case LV_DISPLAY_ROTATION_0:
//     //     // Rotate LCD display
//     //     esp_lcd_panel_swap_xy(panel_handle, false);
//     //     esp_lcd_panel_mirror(panel_handle, true, false);
//     //     break;
//     // case LV_DISPLAY_ROTATION_90:
//     //     // Rotate LCD display
//     //     esp_lcd_panel_swap_xy(panel_handle, true);
//     //     esp_lcd_panel_mirror(panel_handle, true, true);
//     //     break;
//     // case LV_DISPLAY_ROTATION_180:
//     //     // Rotate LCD display
//     //     esp_lcd_panel_swap_xy(panel_handle, false);
//     //     esp_lcd_panel_mirror(panel_handle, false, true);
//     //     break;
//     // case LV_DISPLAY_ROTATION_270:
//     //     // Rotate LCD display
//     //     esp_lcd_panel_swap_xy(panel_handle, true);
//     //     esp_lcd_panel_mirror(panel_handle, false, false);
//     //     break;
//     // }
// }

// static void example_lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
// {
//     example_lvgl_port_update_callback(disp);
//     esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
//     int offsetx1 = area->x1;
//     int offsetx2 = area->x2;
//     int offsety1 = area->y1;
//     int offsety2 = area->y2;
//     // because SPI LCD is big-endian, we need to swap the RGB bytes order
//     lv_draw_sw_rgb565_swap(px_map, (offsetx2 + 1 - offsetx1) * (offsety2 + 1 - offsety1));
//     // copy a buffer's content to a specific area of the display
//     esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, px_map);
// }



// static void example_increase_lvgl_tick(void *arg)
// {
//     /* Tell LVGL how many milliseconds has elapsed */
//     lv_tick_inc(EXAMPLE_LVGL_TICK_PERIOD_MS);
// }

// static void example_lvgl_port_task(void *arg)
// {
//     ESP_LOGI(TAG, "Starting LVGL task");
//     uint32_t time_till_next_ms = 0;
//     while (1) {
//         _lock_acquire(&lvgl_api_lock);
//         time_till_next_ms = lv_timer_handler();
//         _lock_release(&lvgl_api_lock);
//         // in case of triggering a task watch dog time out
//         time_till_next_ms = MAX(time_till_next_ms, EXAMPLE_LVGL_TASK_MIN_DELAY_MS);
//         // in case of lvgl display not ready yet
//         time_till_next_ms = MIN(time_till_next_ms, EXAMPLE_LVGL_TASK_MAX_DELAY_MS);
//         usleep(1000 * time_till_next_ms);
//     }
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "Turn off LCD backlight");
//     gpio_config_t bk_gpio_config = {
//         .mode = GPIO_MODE_OUTPUT,
//         .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_BK_LIGHT
//     };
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
//     // Attach the LCD to the SPI bus
//     ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

//     esp_lcd_panel_handle_t panel_handle = NULL;
//     esp_lcd_panel_dev_config_t panel_config = {
//         .reset_gpio_num = EXAMPLE_PIN_NUM_LCD_RST,
//         .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
//         .bits_per_pixel = 16,
//     };
//     ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));

//     ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
//     ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

//         ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel_handle, x_offset, y_offset));
//         // ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, false));
// //  ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel_handle, false));

//     ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

//     ESP_LOGI(TAG, "Turn on LCD backlight");
//     gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_ON_LEVEL);

//     ESP_LOGI(TAG, "Initialize LVGL library");
//     lv_init();

//     // create a lvgl display
//     lv_display_t *display = lv_display_create(EXAMPLE_LCD_H_RES, EXAMPLE_LCD_V_RES);

//     // alloc draw buffers used by LVGL
//     // it's recommended to choose the size of the draw buffer(s) to be at least 1/10 screen sized
//     size_t draw_buffer_sz = EXAMPLE_LCD_H_RES * EXAMPLE_LVGL_DRAW_BUF_LINES * sizeof(lv_color16_t);

//     void *buf1 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
//     assert(buf1);
//     void *buf2 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
//     assert(buf2);
//     // initialize LVGL draw buffers
//     lv_display_set_buffers(display, buf1, buf2, draw_buffer_sz, LV_DISPLAY_RENDER_MODE_PARTIAL);
//     // associate the mipi panel handle to the display
//     lv_display_set_user_data(display, panel_handle);
//     // set color depth
//     lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
//     // set the callback which can copy the rendered image to an area of the display
//     lv_display_set_flush_cb(display, example_lvgl_flush_cb);

//     ESP_LOGI(TAG, "Install LVGL tick timer");
//     // Tick interface for LVGL (using esp_timer to generate 2ms periodic event)
//     const esp_timer_create_args_t lvgl_tick_timer_args = {
//         .callback = &example_increase_lvgl_tick,
//         .name = "lvgl_tick"
//     };
//     esp_timer_handle_t lvgl_tick_timer = NULL;
//     ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
//     ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, EXAMPLE_LVGL_TICK_PERIOD_MS * 1000));

//     ESP_LOGI(TAG, "Register io panel event callback for LVGL flush ready notification");
//     const esp_lcd_panel_io_callbacks_t cbs = {
//         .on_color_trans_done = example_notify_lvgl_flush_ready,
//     };
//     /* Register done callback */
//     ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io_handle, &cbs, display));


//     ESP_LOGI(TAG, "Create LVGL task");
//     xTaskCreate(example_lvgl_port_task, "LVGL", EXAMPLE_LVGL_TASK_STACK_SIZE, NULL, EXAMPLE_LVGL_TASK_PRIORITY, NULL);
//  // 创建并运行按键扫描任务
//     xTaskCreate(button_task, "button_task", 2048, NULL, 10, NULL);
//     ESP_LOGI(TAG, "Display LVGL Meter Widget");
//     // Lock the mutex due to the LVGL APIs are not thread-safe
//     _lock_acquire(&lvgl_api_lock);
//     example_lvgl_demo_ui(display);
//     _lock_release(&lvgl_api_lock);
// }



/*
 * SPDX-FileCopyrightText: 2021-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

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

#define BUTTON_UP_PIN      GPIO_NUM_5
#define BUTTON_DOWN_PIN    GPIO_NUM_17
#define BUTTON_CONFIRM_PIN GPIO_NUM_18

static const char *TAG = "example";

// Using SPI2 in the example
#define LCD_HOST  SPI2_HOST

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXAMPLE_LCD_PIXEL_CLOCK_HZ     (20 * 1000 * 1000)
#define EXAMPLE_LCD_BK_LIGHT_ON_LEVEL  1
#define EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL

#define EXAMPLE_PIN_NUM_SCLK    39
#define EXAMPLE_PIN_NUM_MOSI    40
#define EXAMPLE_PIN_NUM_LCD_RST     41
#define EXAMPLE_PIN_NUM_LCD_DC      42
#define EXAMPLE_PIN_NUM_LCD_CS      45
#define EXAMPLE_PIN_NUM_BK_LIGHT 47

#define EXAMPLE_LCD_H_RES             135  // 确保这里是 135
#define EXAMPLE_LCD_V_RES             240  // 确保这里是 240

int x_offset = 52;
int y_offset = 40;

// Bit number used to represent command and parameter
#define EXAMPLE_LCD_CMD_BITS           8
#define EXAMPLE_LCD_PARAM_BITS         8

#define EXAMPLE_LVGL_DRAW_BUF_LINES    20 // number of display lines in each draw buffer
#define EXAMPLE_LVGL_TICK_PERIOD_MS    2
#define EXAMPLE_LVGL_TASK_MAX_DELAY_MS 500
#define EXAMPLE_LVGL_TASK_MIN_DELAY_MS 1000 / CONFIG_FREERTOS_HZ
#define EXAMPLE_LVGL_TASK_STACK_SIZE   (8 * 1024)
#define EXAMPLE_LVGL_TASK_PRIORITY     2

// 添加按键处理函数的前置声明
extern void handle_button_up(void);
extern void handle_button_down(void);
extern void handle_button_confirm(void);

// LVGL库不是线程安全的，使用互斥锁保护
static _lock_t lvgl_api_lock;

extern void example_lvgl_demo_ui(lv_disp_t *disp);

// 按键任务 - 修复后的版本
static void button_task(void *pvParameter)
{
    // 1. 配置GPIO
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_UP_PIN) | (1ULL << BUTTON_DOWN_PIN) | (1ULL << BUTTON_CONFIRM_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, // 启用内部上拉电阻
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    ESP_LOGI(TAG, "Button task started. Waiting for input...");

    // 2. 无限循环扫描按键
    while (1) {
        // 读取"向上"按钮
        if (gpio_get_level(BUTTON_UP_PIN) == 0) { // 按下时电平为0
            ESP_LOGI(TAG, "UP button pressed");
            // 使用LVGL API锁保护
            _lock_acquire(&lvgl_api_lock);
            handle_button_up();
            _lock_release(&lvgl_api_lock);
            vTaskDelay(pdMS_TO_TICKS(200)); // 软件消抖：按下后等待200ms
        }

        // 读取"向下"按钮
        if (gpio_get_level(BUTTON_DOWN_PIN) == 0) {
            ESP_LOGI(TAG, "DOWN button pressed");
            _lock_acquire(&lvgl_api_lock);
            handle_button_down();
            _lock_release(&lvgl_api_lock);
            vTaskDelay(pdMS_TO_TICKS(200)); // 软件消抖
        }

        // 读取"确认"按钮
        if (gpio_get_level(BUTTON_CONFIRM_PIN) == 0) {
            ESP_LOGI(TAG, "CONFIRM button pressed");
            _lock_acquire(&lvgl_api_lock);
            handle_button_confirm();
            _lock_release(&lvgl_api_lock);
            vTaskDelay(pdMS_TO_TICKS(200)); // 软件消抖
        }

        vTaskDelay(pdMS_TO_TICKS(20)); // 每20ms扫描一次
    }
}

static bool example_notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    lv_display_t *disp = (lv_display_t *)user_ctx;
    lv_display_flush_ready(disp);
    return false;
}

/* Rotate display and touch, when rotated screen in LVGL. Called when driver parameters are updated. */
static void example_lvgl_port_update_callback(lv_display_t *disp)
{
    esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
    lv_display_rotation_t rotation = lv_display_get_rotation(disp);
    
    // 旋转逻辑已注释，保持当前显示方向
}

static void example_lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    example_lvgl_port_update_callback(disp);
    esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
    int offsetx1 = area->x1;
    int offsetx2 = area->x2;
    int offsety1 = area->y1;
    int offsety2 = area->y2;
    // because SPI LCD is big-endian, we need to swap the RGB bytes order
    lv_draw_sw_rgb565_swap(px_map, (offsetx2 + 1 - offsetx1) * (offsety2 + 1 - offsety1));
    // copy a buffer's content to a specific area of the display
    esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, px_map);
}

static void example_increase_lvgl_tick(void *arg)
{
    /* Tell LVGL how many milliseconds has elapsed */
    lv_tick_inc(EXAMPLE_LVGL_TICK_PERIOD_MS);
}

static void example_lvgl_port_task(void *arg)
{
    ESP_LOGI(TAG, "Starting LVGL task");
    uint32_t time_till_next_ms = 0;
    while (1) {
        _lock_acquire(&lvgl_api_lock);
        time_till_next_ms = lv_timer_handler();
        _lock_release(&lvgl_api_lock);
        // in case of triggering a task watch dog time out
        time_till_next_ms = MAX(time_till_next_ms, EXAMPLE_LVGL_TASK_MIN_DELAY_MS);
        // in case of lvgl display not ready yet
        time_till_next_ms = MIN(time_till_next_ms, EXAMPLE_LVGL_TASK_MAX_DELAY_MS);
        usleep(1000 * time_till_next_ms);
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Turn off LCD backlight");
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_BK_LIGHT
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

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
    // Attach the LCD to the SPI bus
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = EXAMPLE_PIN_NUM_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel_handle, x_offset, y_offset));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

    ESP_LOGI(TAG, "Turn on LCD backlight");
    gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_ON_LEVEL);

    ESP_LOGI(TAG, "Initialize LVGL library");
    lv_init();

    // create a lvgl display
    lv_display_t *display = lv_display_create(EXAMPLE_LCD_H_RES, EXAMPLE_LCD_V_RES);

    // alloc draw buffers used by LVGL
    // it's recommended to choose the size of the draw buffer(s) to be at least 1/10 screen sized
    size_t draw_buffer_sz = EXAMPLE_LCD_H_RES * EXAMPLE_LVGL_DRAW_BUF_LINES * sizeof(lv_color16_t);

    void *buf1 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
    assert(buf1);
    void *buf2 = spi_bus_dma_memory_alloc(LCD_HOST, draw_buffer_sz, 0);
    assert(buf2);
    // initialize LVGL draw buffers
    lv_display_set_buffers(display, buf1, buf2, draw_buffer_sz, LV_DISPLAY_RENDER_MODE_PARTIAL);
    // associate the mipi panel handle to the display
    lv_display_set_user_data(display, panel_handle);
    // set color depth
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    // set the callback which can copy the rendered image to an area of the display
    lv_display_set_flush_cb(display, example_lvgl_flush_cb);

    ESP_LOGI(TAG, "Install LVGL tick timer");
    // Tick interface for LVGL (using esp_timer to generate 2ms periodic event)
    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &example_increase_lvgl_tick,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t lvgl_tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, EXAMPLE_LVGL_TICK_PERIOD_MS * 1000));

    ESP_LOGI(TAG, "Register io panel event callback for LVGL flush ready notification");
    const esp_lcd_panel_io_callbacks_t cbs = {
        .on_color_trans_done = example_notify_lvgl_flush_ready,
    };
    /* Register done callback */
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io_handle, &cbs, display));

    ESP_LOGI(TAG, "Create LVGL task");
    xTaskCreate(example_lvgl_port_task, "LVGL", EXAMPLE_LVGL_TASK_STACK_SIZE, NULL, EXAMPLE_LVGL_TASK_PRIORITY, NULL);
    
    ESP_LOGI(TAG, "Display LVGL Meter Widget");
    // Lock the mutex due to the LVGL APIs are not thread-safe
    _lock_acquire(&lvgl_api_lock);
    example_lvgl_demo_ui(display);
    _lock_release(&lvgl_api_lock);
    
    // 创建并运行按键扫描任务 - 移到UI初始化之后
    ESP_LOGI(TAG, "Create button task");
    xTaskCreate(button_task, "button_task", 4096, NULL, 10, NULL);  // 增加栈大小到4KB
}