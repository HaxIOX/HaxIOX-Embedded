// #include "lvgl.h"

// static lv_obj_t * btn;
// static lv_display_rotation_t rotation = LV_DISP_ROTATION_0;

// static void btn_cb(lv_event_t * e)
// {
//     lv_display_t *disp = lv_event_get_user_data(e);
//     rotation++;
//     if (rotation > LV_DISP_ROTATION_270) {
//         rotation = LV_DISP_ROTATION_0;
//     }
//     lv_disp_set_rotation(disp, rotation);
// }
// static void set_angle(void * obj, int32_t v)
// {
//     lv_arc_set_value(obj, v);
// }

// void example_lvgl_demo_ui(lv_display_t *disp)
// {
//     lv_obj_t *scr = lv_display_get_screen_active(disp);

//     btn = lv_button_create(scr);
//     lv_obj_t * lbl = lv_label_create(btn);
//     lv_label_set_text_static(lbl, LV_SYMBOL_REFRESH" ROTATE");
//     // lv_obj_align(btn, LV_ALIGN_BOTTOM_LEFT, 30, -30);
//     // lv_obj_center(btn); // 将按钮置于其父对象(屏幕)的中心
// lv_obj_align(btn, LV_ALIGN_BOTTOM_LEFT, 0, 0);
//     /*Button event*/
//     lv_obj_add_event_cb(btn, btn_cb, LV_EVENT_CLICKED, disp);
//     /*Create an Arc*/
//     // lv_obj_t * arc = lv_arc_create(scr);
//     // lv_arc_set_rotation(arc, 270);
//     // lv_arc_set_bg_angles(arc, 0, 360);
//     // lv_obj_remove_style(arc, NULL, LV_PART_KNOB);   /*Be sure the knob is not displayed*/
//     // lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);  /*To not allow adjusting by click*/
//     // lv_obj_center(arc);

//     // lv_anim_t a;
//     // lv_anim_init(&a);
//     // lv_anim_set_var(&a, arc);
//     // lv_anim_set_exec_cb(&a, set_angle);
//     // lv_anim_set_duration(&a, 1000);
//     // lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);    /*Just for the demo*/
//     // lv_anim_set_repeat_delay(&a, 500);
//     // lv_anim_set_values(&a, 0, 100);
//     // lv_anim_start(&a);
// }


/*
 * LVGL 8.3.11 简洁菜单界面
 * 适用于1.14寸ST7789屏幕 (135x240) - 竖屏模式
 * 支持物理按键导航
 * 
 * 解决栈溢出问题的优化版本
 */

// #include "lvgl.h"
// #include <stdio.h>

// // 推荐的LVGL任务配置
// #define LVGL_TASK_STACK_SIZE    (8192)  // 增加到8KB，更安全
// #define LVGL_TASK_PRIORITY      (2)     // 适中优先级

// // 菜单配置 - 针对135x240竖屏优化，纵向布局
// #define MENU_ITEM_COUNT 3
// #define ITEM_WIDTH 120        // 适合135宽度
// #define ITEM_HEIGHT 50        // 增加高度适合纵向布局
// #define MENU_SPACING 15       // 纵向间距

// // 菜单项数据结构
// typedef struct {
//     const char* icon;
//     const char* label;
//     void (*callback)(void);
// } menu_item_t;

// // 全局变量 - 使用静态分配避免栈上大量变量
// static lv_obj_t *menu_container = NULL;
// static lv_obj_t *menu_items[MENU_ITEM_COUNT] = {NULL};
// static int current_selection = 0;
// static lv_disp_t *display = NULL;

// // 菜单项回调函数
// static void wifi_callback(void) {
//     printf("WiFi Settings Selected\n");
//     // WiFi设置功能实现
// }

// static void settings_callback(void) {
//     printf("System Settings Selected\n");
//     // 系统设置功能实现
// }

// static void power_callback(void) {
//     printf("Power Management Selected\n");
//     // 电源管理功能实现
// }

// // 菜单项定义 - 修正为3个不同的功能项
// static const menu_item_t menu_data[MENU_ITEM_COUNT] = {
//     {LV_SYMBOL_WIFI, "WiFi", wifi_callback},
//     {LV_SYMBOL_SETTINGS, "Settings", settings_callback},
//     {LV_SYMBOL_POWER, "Power", power_callback}
// };

// // 更新菜单选中状态 - 适配LVGL 8.3.11
// static void update_menu_selection(void) {
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] == NULL) continue;
        
//         if (i == current_selection) {
//             // 选中状态：高亮显示
//             lv_obj_add_state(menu_items[i], LV_STATE_PRESSED);
//             lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x2196F3), LV_STATE_PRESSED);
//             lv_obj_set_style_text_color(menu_items[i], lv_color_white(), LV_STATE_PRESSED);
//         } else {
//             // 未选中状态：移除高亮
//             lv_obj_clear_state(menu_items[i], LV_STATE_PRESSED);
//         }
//     }
// }

// // 创建单个菜单项 - 纵向布局优化
// static lv_obj_t* create_menu_item(lv_obj_t *parent, int index) {
//     if (parent == NULL || index >= MENU_ITEM_COUNT) {
//         return NULL;
//     }
    
//     // 创建按钮容器
//     lv_obj_t *item = lv_btn_create(parent);  // LVGL 8.3.11使用lv_btn_create
//     if (item == NULL) return NULL;
    
//     // 设置尺寸适合纵向布局
//     lv_obj_set_size(item, ITEM_WIDTH, ITEM_HEIGHT);
    
//     // 设置默认样式
//     lv_obj_set_style_bg_color(item, lv_color_hex(0xF5F5F5), LV_PART_MAIN);
//     lv_obj_set_style_border_color(item, lv_color_hex(0xE0E0E0), LV_PART_MAIN);
//     lv_obj_set_style_border_width(item, 1, LV_PART_MAIN);
//     lv_obj_set_style_radius(item, 8, LV_PART_MAIN);
    
//     // 设置选中状态样式
//     lv_obj_set_style_bg_color(item, lv_color_hex(0x2196F3), LV_STATE_PRESSED);
//     lv_obj_set_style_text_color(item, lv_color_white(), LV_STATE_PRESSED);
    
//     // 创建图标和文字的容器
//     lv_obj_t *content = lv_obj_create(item);
//     lv_obj_remove_style_all(content);
//     lv_obj_set_size(content, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
//     lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
//     // 创建图标标签
//     lv_obj_t *icon_label = lv_label_create(content);
//     if (icon_label != NULL) {
//         lv_label_set_text_static(icon_label, menu_data[index].icon);
//         lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_14, LV_PART_MAIN);
//     }
    
//     // 创建文字标签
//     lv_obj_t *text_label = lv_label_create(content);
//     if (text_label != NULL) {
//         lv_label_set_text_static(text_label, menu_data[index].label);
//         lv_obj_set_style_text_font(text_label, &lv_font_montserrat_14, LV_PART_MAIN);
//     }
    
//     return item;
// }

// // 物理按键处理函数 - 纵向导航
// void handle_button_up(void) {
//     current_selection = (current_selection - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
//     update_menu_selection();
// }

// void handle_button_down(void) {
//     current_selection = (current_selection + 1) % MENU_ITEM_COUNT;
//     update_menu_selection();
// }

// // 确认按键处理函数
// void handle_button_confirm(void) {
//     if (menu_data[current_selection].callback) {
//         menu_data[current_selection].callback();
//     }
// }

// // 主界面创建函数 - LVGL 8.3.11适配版本
// void example_lvgl_demo_ui(lv_disp_t *disp) {  // LVGL 8.3.11使用lv_disp_t
//     if (disp == NULL) return;
    
//     display = disp;
//     lv_obj_t *scr = lv_disp_get_scr_act(disp);  // LVGL 8.3.11使用lv_disp_get_scr_act
//     if (scr == NULL) return;
    
//     // 设置屏幕背景色
//     lv_obj_set_style_bg_color(scr, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    
//     // 创建标题
//     lv_obj_t *title = lv_label_create(scr);
//     if (title != NULL) {
//         lv_label_set_text_static(title, "Main Menu");
//         lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//         lv_obj_set_style_text_color(title, lv_color_hex(0x333333), LV_PART_MAIN);
//         lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);
//     }
    
//     // 创建菜单容器 - 纵向布局
//     menu_container = lv_obj_create(scr);
//     if (menu_container == NULL) return;
    
//     // 移除默认样式
//     lv_obj_remove_style_all(menu_container);
    
//     // 设置容器大小和位置
//     lv_obj_set_size(menu_container, ITEM_WIDTH + 20, (ITEM_HEIGHT + MENU_SPACING) * MENU_ITEM_COUNT);
//     lv_obj_align(menu_container, LV_ALIGN_CENTER, 0, 10);
    
//     // 设置为纵向弹性布局
//     lv_obj_set_flex_flow(menu_container, LV_FLEX_FLOW_COLUMN);
//     lv_obj_set_flex_align(menu_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
//     lv_obj_set_style_opa(menu_container, MENU_SPACING, LV_PART_MAIN);
    
//     // 创建菜单项
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         menu_items[i] = create_menu_item(menu_container, i);
//     }
    
//     // 添加底部提示信息
//     lv_obj_t *hint = lv_label_create(scr);
//     if (hint != NULL) {
//         lv_label_set_text_static(hint, "↑↓ Navigate •");
//         lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, LV_PART_MAIN);
//         lv_obj_set_style_text_color(hint, lv_color_hex(0x666666), LV_PART_MAIN);
//         lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -10);
//     }
    
//     // 初始化选中第一个菜单项
//     current_selection = 0;
//     update_menu_selection();
// }

// // 触摸事件处理（可选）
// static void menu_item_click_cb(lv_event_t * e) {
//     lv_obj_t * obj = lv_event_get_target(e);
    
//     // 找到被点击的菜单项索引
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] == obj) {
//             current_selection = i;
//             update_menu_selection();
//             if (menu_data[i].callback) {
//                 menu_data[i].callback();
//             }
//             break;
//         }
//     }
// }

// // 为菜单项添加触摸事件（可选调用）
// void add_touch_events(void) {
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] != NULL) {
//             lv_obj_add_event_cb(menu_items[i], menu_item_click_cb, LV_EVENT_CLICKED, NULL);
//         }
//     }
// }


































/*
   多界面菜单系统
 * 适用于1.14寸ST7789屏幕 (135x240) - 竖屏模式
 * 支持物理按键导航和界面切换
 */

#include "lvgl.h"
#include <stdio.h>
#include "esp_log.h"
// #include "esp_camera.h"  // 如果需要摄像头功能

static const char *UI_TAG = "ui";

// 界面枚举
typedef enum {
    SCREEN_MAIN_MENU = 0,
    SCREEN_WIFI_SETTINGS,
    SCREEN_SYSTEM_SETTINGS,
    SCREEN_CAMERA_VIEW,
    SCREEN_HELLO_WORLD,
    SCREEN_MAX
} screen_type_t;

// 菜单配置
#define MENU_ITEM_COUNT 4  // 增加到4个菜单项
#define ITEM_WIDTH 120
#define ITEM_HEIGHT 45
#define MENU_SPACING 12

// 菜单项数据结构
typedef struct {
    const char* icon;
    const char* label;
    screen_type_t target_screen;
    void (*callback)(void);
} menu_item_t;

// 全局变量
static lv_obj_t *current_screen = NULL;
static lv_obj_t *menu_container = NULL;
static lv_obj_t *menu_items[MENU_ITEM_COUNT] = {NULL};
static int current_selection = 0;
static screen_type_t active_screen = SCREEN_MAIN_MENU;
static lv_disp_t *display = NULL;

// 前置声明
static void create_main_menu(void);
static void create_wifi_screen(void);
static void create_settings_screen(void);
static void create_hello_screen(void);
static void create_camera_screen(void);
static void switch_to_screen(screen_type_t screen_type);
static void go_back_to_main_menu(void);

// =================================================================
// 屏幕创建函数
// =================================================================

// 创建Hello World界面
static void create_hello_screen(void) {
    ESP_LOGI(UI_TAG, "Creating Hello World screen");
    
    if (current_screen) {
        lv_obj_del(current_screen);
    }
    
    current_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x1E88E5), LV_PART_MAIN);
    
    // 标题
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, "Hello World!");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);
    
    // 内容区域
    lv_obj_t *content = lv_label_create(current_screen);
    lv_label_set_text_static(content, 
        "Welcome to ESP32!\n\n"
        "This is a demo screen\n"
        "showing how to create\n"
        "new interfaces.\n\n"
        "Press CONFIRM to go back");
    lv_obj_set_style_text_align(content, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(content, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(content, LV_ALIGN_CENTER, 0, 0);
    
    // 返回提示
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back to Menu");
    lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
    lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
}

// 创建WiFi设置界面
static void create_wifi_screen(void) {
    ESP_LOGI(UI_TAG, "Creating WiFi settings screen");
    
    if (current_screen) {
        lv_obj_del(current_screen);
    }
    
    current_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    
    // 标题
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, LV_SYMBOL_WIFI " WiFi Settings");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 模拟WiFi状态信息
    lv_obj_t *status = lv_label_create(current_screen);
    lv_label_set_text_static(status, 
        "Status: Connected\n"
        "SSID: MyWiFi_Network\n"
        "IP: 192.168.1.100\n"
        "Signal: ▂▄▆█ (Strong)\n\n"
        "Scan for networks...\n"
        "Change password...\n"
        "Advanced settings...");
    lv_obj_set_style_text_color(status, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(status, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back to Menu");
    lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
    lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
}

// 创建系统设置界面
static void create_settings_screen(void) {
    ESP_LOGI(UI_TAG, "Creating system settings screen");
    
    if (current_screen) {
        lv_obj_del(current_screen);
    }
    
    current_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(current_screen, lv_color_hex(0xFF9800), LV_PART_MAIN);
    
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, LV_SYMBOL_SETTINGS " System Settings");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    lv_obj_t *settings_list = lv_label_create(current_screen);
    lv_label_set_text_static(settings_list,
        "► Display Brightness\n"
        "► Sleep Timeout\n"
        "► Language: English\n"
        "► Time Zone: UTC+8\n"
        "► Auto Update: ON\n"
        "► Debug Mode: OFF\n"
        "► Factory Reset\n"
        "► About System");
    lv_obj_set_style_text_color(settings_list, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(settings_list, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back to Menu");
    lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
    lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
}

// 创建摄像头预览界面
static void create_camera_screen(void) {
    ESP_LOGI(UI_TAG, "Creating camera screen");
    
    if (current_screen) {
        lv_obj_del(current_screen);
    }
    
    current_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x000000), LV_PART_MAIN);
    
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, LV_SYMBOL_VIDEO " Camera");
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    
    // 模拟摄像头预览区域
    lv_obj_t *preview_area = lv_obj_create(current_screen);
    lv_obj_set_size(preview_area, 100, 80);
    lv_obj_set_style_bg_color(preview_area, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_border_color(preview_area, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_border_width(preview_area, 2, LV_PART_MAIN);
    lv_obj_align(preview_area, LV_ALIGN_CENTER, 0, -20);
    
    lv_obj_t *preview_text = lv_label_create(preview_area);
    lv_label_set_text_static(preview_text, "Camera\nPreview\nArea");
    lv_obj_set_style_text_color(preview_text, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_align(preview_text, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(preview_text);
    
    // 摄像头控制信息
    lv_obj_t *controls = lv_label_create(current_screen);
    lv_label_set_text_static(controls,
        "Resolution: 640x480\n"
        "FPS: 15\n"
        "Status: Ready");
    lv_obj_set_style_text_color(controls, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
    lv_obj_set_style_text_align(controls, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(controls, LV_ALIGN_CENTER, 0, 60);
    
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back to Menu");
    lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
    lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -5);
    
    // 在这里可以添加实际的摄像头初始化代码
    // init_camera_preview();
}

// =================================================================
// 主菜单相关函数
// =================================================================

// 菜单项回调函数
static void wifi_callback(void) {
    ESP_LOGI(UI_TAG, "Opening WiFi Settings");
    switch_to_screen(SCREEN_WIFI_SETTINGS);
}

static void settings_callback(void) {
    ESP_LOGI(UI_TAG, "Opening System Settings");
    switch_to_screen(SCREEN_SYSTEM_SETTINGS);
}

static void camera_callback(void) {
    ESP_LOGI(UI_TAG, "Opening Camera");
    switch_to_screen(SCREEN_CAMERA_VIEW);
}

static void hello_callback(void) {
    ESP_LOGI(UI_TAG, "Opening Hello World");
    switch_to_screen(SCREEN_HELLO_WORLD);
}

// 菜单项定义
static const menu_item_t menu_data[MENU_ITEM_COUNT] = {
    {LV_SYMBOL_WIFI, "WiFi", SCREEN_WIFI_SETTINGS, wifi_callback},
    {LV_SYMBOL_SETTINGS, "Settings", SCREEN_SYSTEM_SETTINGS, settings_callback},
    {LV_SYMBOL_VIDEO, "Camera", SCREEN_CAMERA_VIEW, camera_callback},
    {LV_SYMBOL_HOME, "Hello", SCREEN_HELLO_WORLD, hello_callback}
};

// 更新菜单选中状态
static void update_menu_selection(void) {
    if (active_screen != SCREEN_MAIN_MENU) return;
    
    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
        if (menu_items[i] == NULL) continue;
        
        if (i == current_selection) {
            lv_obj_add_state(menu_items[i], LV_STATE_PRESSED);
            lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x2196F3), LV_STATE_PRESSED);
            lv_obj_set_style_text_color(menu_items[i], lv_color_white(), LV_STATE_PRESSED);
        } else {
            lv_obj_clear_state(menu_items[i], LV_STATE_PRESSED);
        }
    }
    lv_obj_invalidate(menu_container);
}

// 创建单个菜单项
static lv_obj_t* create_menu_item(lv_obj_t *parent, int index) {
    if (parent == NULL || index >= MENU_ITEM_COUNT) return NULL;
    
    lv_obj_t *item = lv_btn_create(parent);
    if (item == NULL) return NULL;
    
    lv_obj_set_size(item, ITEM_WIDTH, ITEM_HEIGHT);
    lv_obj_set_style_bg_color(item, lv_color_hex(0xF5F5F5), LV_PART_MAIN);
    lv_obj_set_style_border_color(item, lv_color_hex(0xE0E0E0), LV_PART_MAIN);
    lv_obj_set_style_border_width(item, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(item, 6, LV_PART_MAIN);
    lv_obj_set_style_bg_color(item, lv_color_hex(0x2196F3), LV_STATE_PRESSED);
    lv_obj_set_style_text_color(item, lv_color_white(), LV_STATE_PRESSED);
    
    lv_obj_t *content = lv_obj_create(item);
    lv_obj_remove_style_all(content);
    lv_obj_set_size(content, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_ROW);  // 改为水平布局，节省空间
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    lv_obj_t *icon_label = lv_label_create(content);
    if (icon_label != NULL) {
        lv_label_set_text_static(icon_label, menu_data[index].icon);
        lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_14, LV_PART_MAIN);
    }
    
    lv_obj_t *text_label = lv_label_create(content);
    if (text_label != NULL) {
        lv_label_set_text_static(text_label, menu_data[index].label);
        lv_obj_set_style_text_font(text_label, &lv_font_montserrat_14, LV_PART_MAIN);
        lv_obj_set_style_pad_left(text_label, 8, LV_PART_MAIN);  // 图标和文字间距
    }
    
    return item;
}

// 创建主菜单
static void create_main_menu(void) {
    ESP_LOGI(UI_TAG, "Creating main menu");
    
    if (current_screen) {
        lv_obj_del(current_screen);
    }
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    
    // 标题
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text_static(title, "Main Menu");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);
    
    // 菜单容器
    menu_container = lv_obj_create(scr);
    lv_obj_remove_style_all(menu_container);
    lv_obj_set_size(menu_container, ITEM_WIDTH + 20, (ITEM_HEIGHT + MENU_SPACING) * MENU_ITEM_COUNT);
    lv_obj_align(menu_container, LV_ALIGN_CENTER, 0, 5);
    lv_obj_set_flex_flow(menu_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(menu_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(menu_container, MENU_SPACING, LV_PART_MAIN);
    
    // 创建菜单项
    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
        menu_items[i] = create_menu_item(menu_container, i);
    }
    
    // 底部提示
    lv_obj_t *hint = lv_label_create(scr);
    lv_label_set_text_static(hint, "↑↓ Navigate • ● Select");
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(hint, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -5);
    
    current_screen = NULL;  // 主菜单不需要单独的screen对象
    current_selection = 0;
    update_menu_selection();
}

// =================================================================
// 界面切换函数
// =================================================================

static void switch_to_screen(screen_type_t screen_type) {
    active_screen = screen_type;
    
    switch (screen_type) {
        case SCREEN_MAIN_MENU:
            create_main_menu();
            break;
        case SCREEN_WIFI_SETTINGS:
            create_wifi_screen();
            break;
        case SCREEN_SYSTEM_SETTINGS:
            create_settings_screen();
            break;
        case SCREEN_CAMERA_VIEW:
            create_camera_screen();
            break;
        case SCREEN_HELLO_WORLD:
            create_hello_screen();
            break;
        default:
            ESP_LOGE(UI_TAG, "Unknown screen type: %d", screen_type);
            break;
    }
}

static void go_back_to_main_menu(void) {
    ESP_LOGI(UI_TAG, "Going back to main menu");
    switch_to_screen(SCREEN_MAIN_MENU);
}

// =================================================================
// 按键处理函数
// =================================================================

void handle_button_up(void) {
    if (active_screen == SCREEN_MAIN_MENU) {
        current_selection = (current_selection - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
        ESP_LOGI(UI_TAG, "Button UP - Current selection: %d", current_selection);
        update_menu_selection();
    }
    // 在其他界面可以添加不同的UP按键功能
}

void handle_button_down(void) {
    if (active_screen == SCREEN_MAIN_MENU) {
        current_selection = (current_selection + 1) % MENU_ITEM_COUNT;
        ESP_LOGI(UI_TAG, "Button DOWN - Current selection: %d", current_selection);
        update_menu_selection();
    }
    // 在其他界面可以添加不同的DOWN按键功能
}

void handle_button_confirm(void) {
    ESP_LOGI(UI_TAG, "Button CONFIRM pressed on screen: %d", active_screen);
    
    if (active_screen == SCREEN_MAIN_MENU) {
        // 主菜单中，执行选中项的回调函数
        if (current_selection >= 0 && current_selection < MENU_ITEM_COUNT) {
            if (menu_data[current_selection].callback) {
                menu_data[current_selection].callback();
            }
        }
    } else {
        // 在其他界面中，返回主菜单
        go_back_to_main_menu();
    }
}

// =================================================================
// 主要接口函数
// =================================================================

void example_lvgl_demo_ui(lv_disp_t *disp) {
    if (disp == NULL) {
        ESP_LOGE(UI_TAG, "Display is NULL");
        return;
    }
    
    display = disp;
    ESP_LOGI(UI_TAG, "Initializing multi-screen UI system");
    
    // 初始化主菜单
    active_screen = SCREEN_MAIN_MENU;
    create_main_menu();
    
    ESP_LOGI(UI_TAG, "Multi-screen UI system initialized successfully");
}

// 可选的触摸事件处理
void add_touch_events(void) {
    // 如果需要触摸支持可以在这里实现
    ESP_LOGI(UI_TAG, "Touch events can be added here if needed");
}

































































/*
 * LVGL 8.3.11 简洁菜单界面
 * 适用于1.14寸ST7789屏幕 (135x240) - 竖屏模式
 * 支持物理按键导航
 * 
 * 解决栈溢出问题的优化版本
 */

// #include "lvgl.h"
// #include <stdio.h>

// // 推荐的LVGL任务配置
// #define LVGL_TASK_STACK_SIZE    (8192)  // 增加到8KB，更安全
// #define LVGL_TASK_PRIORITY      (2)     // 适中优先级

// // 菜单配置 - 针对135x240竖屏优化，纵向布局
// #define MENU_ITEM_COUNT 3
// #define ITEM_WIDTH 120        // 适合135宽度
// #define ITEM_HEIGHT 50        // 增加高度适合纵向布局
// #define MENU_SPACING 15       // 纵向间距

// // 菜单项数据结构
// typedef struct {
//     const char* icon;
//     const char* label;
//     void (*callback)(void);
// } menu_item_t;

// // 全局变量 - 使用静态分配避免栈上大量变量
// static lv_obj_t *menu_container = NULL;
// static lv_obj_t *menu_items[MENU_ITEM_COUNT] = {NULL};
// static int current_selection = 0;
// static lv_disp_t *display = NULL;

// // 菜单项回调函数
// static void wifi_callback(void) {
//     printf("WiFi Settings Selected\n");
//     // WiFi设置功能实现
// }

// static void settings_callback(void) {
//     printf("System Settings Selected\n");
//     // 系统设置功能实现
// }

// static void power_callback(void) {
//     printf("Power Management Selected\n");
//     // 电源管理功能实现
// }

// // 菜单项定义 - 修正为3个不同的功能项
// static const menu_item_t menu_data[MENU_ITEM_COUNT] = {
//     {LV_SYMBOL_WIFI, "WiFi", wifi_callback},
//     {LV_SYMBOL_SETTINGS, "Settings", settings_callback},
//     {LV_SYMBOL_POWER, "Power", power_callback}
// };

// // 更新菜单选中状态 - 适配LVGL 8.3.11
// static void update_menu_selection(void) {
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] == NULL) continue;
        
//         if (i == current_selection) {
//             // 选中状态：高亮显示
//             lv_obj_add_state(menu_items[i], LV_STATE_PRESSED);
//             lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x2196F3), LV_STATE_PRESSED);
//             lv_obj_set_style_text_color(menu_items[i], lv_color_white(), LV_STATE_PRESSED);
//         } else {
//             // 未选中状态：移除高亮
//             lv_obj_clear_state(menu_items[i], LV_STATE_PRESSED);
//         }
//     }
// }

// // 创建单个菜单项 - 纵向布局优化
// static lv_obj_t* create_menu_item(lv_obj_t *parent, int index) {
//     if (parent == NULL || index >= MENU_ITEM_COUNT) {
//         return NULL;
//     }
    
//     // 创建按钮容器
//     lv_obj_t *item = lv_btn_create(parent);  // LVGL 8.3.11使用lv_btn_create
//     if (item == NULL) return NULL;
    
//     // 设置尺寸适合纵向布局
//     lv_obj_set_size(item, ITEM_WIDTH, ITEM_HEIGHT);
    
//     // 设置默认样式
//     lv_obj_set_style_bg_color(item, lv_color_hex(0xF5F5F5), LV_PART_MAIN);
//     lv_obj_set_style_border_color(item, lv_color_hex(0xE0E0E0), LV_PART_MAIN);
//     lv_obj_set_style_border_width(item, 1, LV_PART_MAIN);
//     lv_obj_set_style_radius(item, 8, LV_PART_MAIN);
    
//     // 设置选中状态样式
//     lv_obj_set_style_bg_color(item, lv_color_hex(0x2196F3), LV_STATE_PRESSED);
//     lv_obj_set_style_text_color(item, lv_color_white(), LV_STATE_PRESSED);
    
//     // 创建图标和文字的容器
//     lv_obj_t *content = lv_obj_create(item);
//     lv_obj_remove_style_all(content);
//     lv_obj_set_size(content, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
//     lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
//     // 创建图标标签
//     lv_obj_t *icon_label = lv_label_create(content);
//     if (icon_label != NULL) {
//         lv_label_set_text_static(icon_label, menu_data[index].icon);
//         lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_14, LV_PART_MAIN);
//     }
    
//     // 创建文字标签
//     lv_obj_t *text_label = lv_label_create(content);
//     if (text_label != NULL) {
//         lv_label_set_text_static(text_label, menu_data[index].label);
//         lv_obj_set_style_text_font(text_label, &lv_font_montserrat_14, LV_PART_MAIN);
//     }
    
//     return item;
// }

// // 物理按键处理函数 - 纵向导航
// void handle_button_up(void) {
//     current_selection = (current_selection - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
//     update_menu_selection();
// }

// void handle_button_down(void) {
//     current_selection = (current_selection + 1) % MENU_ITEM_COUNT;
//     update_menu_selection();
// }

// // 确认按键处理函数
// void handle_button_confirm(void) {
//     if (menu_data[current_selection].callback) {
//         menu_data[current_selection].callback();
//     }
// }

// // 主界面创建函数 - LVGL 8.3.11适配版本
// void example_lvgl_demo_ui(lv_disp_t *disp) {  // LVGL 8.3.11使用lv_disp_t
//     if (disp == NULL) return;
    
//     display = disp;
//     lv_obj_t *scr = lv_disp_get_scr_act(disp);  // LVGL 8.3.11使用lv_disp_get_scr_act
//     if (scr == NULL) return;
    
//     // 设置屏幕背景色
//     lv_obj_set_style_bg_color(scr, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    
//     // 创建标题
//     lv_obj_t *title = lv_label_create(scr);
//     if (title != NULL) {
//         lv_label_set_text_static(title, "Main Menu");
//         lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//         lv_obj_set_style_text_color(title, lv_color_hex(0x333333), LV_PART_MAIN);
//         lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);
//     }
    
//     // 创建菜单容器 - 纵向布局
//     menu_container = lv_obj_create(scr);
//     if (menu_container == NULL) return;
    
//     // 移除默认样式
//     lv_obj_remove_style_all(menu_container);
    
//     // 设置容器大小和位置
//     lv_obj_set_size(menu_container, ITEM_WIDTH + 20, (ITEM_HEIGHT + MENU_SPACING) * MENU_ITEM_COUNT);
//     lv_obj_align(menu_container, LV_ALIGN_CENTER, 0, 10);
    
//     // 设置为纵向弹性布局
//     lv_obj_set_flex_flow(menu_container, LV_FLEX_FLOW_COLUMN);
//     lv_obj_set_flex_align(menu_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
//     lv_obj_set_style_gap(menu_container, MENU_SPACING, LV_PART_MAIN);
    
//     // 创建菜单项
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         menu_items[i] = create_menu_item(menu_container, i);
//     }
    
//     // 添加底部提示信息
//     lv_obj_t *hint = lv_label_create(scr);
//     if (hint != NULL) {
//         lv_label_set_text_static(hint, "↑↓ Navigate • Enter Select");
//         lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, LV_PART_MAIN);
//         lv_obj_set_style_text_color(hint, lv_color_hex(0x666666), LV_PART_MAIN);
//         lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -10);
//     }
    
//     // 初始化选中第一个菜单项
//     current_selection = 0;
//     update_menu_selection();
// }

// // 触摸事件处理（可选）
// static void menu_item_click_cb(lv_event_t * e) {
//     lv_obj_t * obj = lv_event_get_target(e);
    
//     // 找到被点击的菜单项索引
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] == obj) {
//             current_selection = i;
//             update_menu_selection();
//             if (menu_data[i].callback) {
//                 menu_data[i].callback();
//             }
//             break;
//         }
//     }
// }

// // 为菜单项添加触摸事件（可选调用）
// void add_touch_events(void) {
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] != NULL) {
//             lv_obj_add_event_cb(menu_items[i], menu_item_click_cb, LV_EVENT_CLICKED, NULL);
//         }
//     }
// }
