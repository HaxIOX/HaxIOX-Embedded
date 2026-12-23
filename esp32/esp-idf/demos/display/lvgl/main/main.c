#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

// 声明一个来自lvgl_port组件的显示句柄
extern lv_disp_t *disp;

// 一个简单的LVGL演示函数
void lvgl_ui_demo(void)
{
    // 在屏幕中央创建一个标签
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "Hello, LVGL!");
    lv_obj_center(label);
}

void app_main(void)
{
    // 初始化LVGL和显示驱动，这是官方组件提供的“一键启动”函数
    // 它会根据你在menuconfig里的设置自动配置好所有东西
    lvgl_port_init();

    // 调用你自己的UI创建函数
    lvgl_ui_demo();

    // 主循环，你可以在这里做别的事情。
    // LVGL的刷新和事件处理由lvgl_port组件在后台自动完成。
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}