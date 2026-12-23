// #include "lvgl_ui.h"
// #include "lvgl.h"
// #include <stdio.h>
// #include "esp_log.h"

// static const char *UI_TAG = "ui";

// // 界面枚举
// typedef enum {
//     SCREEN_MAIN_MENU = 0,
//     SCREEN_WIFI_SETTINGS,
//     SCREEN_SYSTEM_SETTINGS,
//     SCREEN_CAMERA_VIEW,
//     SCREEN_HELLO_WORLD,
//     SCREEN_MAX
// } screen_type_t;

// // 菜单配置
// #define MENU_ITEM_COUNT 4
// #define ITEM_WIDTH 120
// #define ITEM_HEIGHT 40
// #define MENU_SPACING 10

// // 菜单项数据结构
// typedef struct {
//     const char* icon;
//     const char* label;
//     screen_type_t target_screen;
//     void (*callback)(void);
// } menu_item_t;

// // 全局变量
// static lv_obj_t *current_screen = NULL;
// static lv_obj_t *menu_container = NULL;
// static lv_obj_t *menu_items[MENU_ITEM_COUNT] = {NULL};
// static lv_obj_t *camera_img = NULL;
// static int current_selection = 0;
// static screen_type_t active_screen = SCREEN_MAIN_MENU;

// // 外部函数声明
// extern esp_err_t start_camera_preview(lv_obj_t *img_obj);
// extern void stop_camera_preview(void);

// // 前置声明
// static void create_main_menu(void);
// static void create_wifi_screen(void);
// static void create_settings_screen(void);
// static void create_hello_screen(void);
// static void create_camera_screen(void);
// static void switch_to_screen(screen_type_t screen_type);
// static void go_back_to_main_menu(void);

// // 创建Hello World界面
// static void create_hello_screen(void) {
//     ESP_LOGI(UI_TAG, "Creating Hello World screen");
    
//     if (current_screen) {
//         lv_obj_del(current_screen);
//     }
    
//     current_screen = lv_obj_create(lv_scr_act());
//     lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x1E88E5), LV_PART_MAIN);
//     lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
//     // 标题
//     lv_obj_t *title = lv_label_create(current_screen);
//     lv_label_set_text_static(title, "Hello World!");
//     lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//     lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
//     lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);
    
//     // 内容区域
//     lv_obj_t *content = lv_label_create(current_screen);
//     lv_label_set_text_static(content, 
//         "welcom to use Esp32!\n\n"
//         "This is a demo interface\n"
//         "display how to create\n"
//         "a new user interface.\n\n"
//         "Press the confirm key to return to the main menu");
//     lv_obj_set_style_text_align(content, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
//     lv_obj_set_style_text_color(content, lv_color_white(), LV_PART_MAIN);
//     lv_obj_align(content, LV_ALIGN_CENTER, 0, 0);
    
//     // 返回提示
//     lv_obj_t *back_hint = lv_label_create(current_screen);
//     lv_label_set_text_static(back_hint, "● Back");
//     lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
//     lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
// }

// // 创建WiFi设置界面
// static void create_wifi_screen(void) {
//     ESP_LOGI(UI_TAG, "Creating WiFi settings screen");
    
//     if (current_screen) {
//         lv_obj_del(current_screen);
//     }
    
//     current_screen = lv_obj_create(lv_scr_act());
//     lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x4CAF50), LV_PART_MAIN);
//     lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
//     // 标题
//     lv_obj_t *title = lv_label_create(current_screen);
//     lv_label_set_text_static(title, LV_SYMBOL_WIFI " WiFi Settings");
//     lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//     lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
//     lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
//     // WiFi状态信息
//     lv_obj_t *status = lv_label_create(current_screen);
//     lv_label_set_text_static(status, 
//         "Status: Connected\n"
//         "Network: MyWiFi_Network\n"
//         "IP: 192.168.1.100\n"
//         "Signal: ▂▄▆█ (Strong)\n\n"
//         "Scanning networks...\n"
//         "Changing password...\n"
//         "Advanced settings...");
//     lv_obj_set_style_text_color(status, lv_color_white(), LV_PART_MAIN);
//     lv_obj_align(status, LV_ALIGN_CENTER, 0, -10);
    
//     lv_obj_t *back_hint = lv_label_create(current_screen);
//     lv_label_set_text_static(back_hint, "● Back");
//     lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
//     lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
// }

// // 创建系统设置界面
// static void create_settings_screen(void) {
//     ESP_LOGI(UI_TAG, "Creating system settings screen");
    
//     if (current_screen) {
//         lv_obj_del(current_screen);
//     }
    
//     current_screen = lv_obj_create(lv_scr_act());
//     lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_style_bg_color(current_screen, lv_color_hex(0xFF9800), LV_PART_MAIN);
//     lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
//     lv_obj_t *title = lv_label_create(current_screen);
//     lv_label_set_text_static(title, LV_SYMBOL_SETTINGS " System Settings");
//     lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//     lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
//     lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
//     lv_obj_t *settings_list = lv_label_create(current_screen);
//     lv_label_set_text_static(settings_list,
//         "► Screen Brightness\n"
//         "► Sleep Time\n"
//         "► Language: Chinese\n"
//         "► Time Zone: UTC+8\n"
//         "► Auto Update: Enabled\n"
//         "► Debug Mode: Disabled\n"
//         "► Factory Reset\n"
//         "► About System");
//     lv_obj_set_style_text_color(settings_list, lv_color_white(), LV_PART_MAIN);
//     lv_obj_align(settings_list, LV_ALIGN_CENTER, 0, -10);
    
//     lv_obj_t *back_hint = lv_label_create(current_screen);
//     lv_label_set_text_static(back_hint, "● Back");
//     lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
//     lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
// }

// // 创建摄像头预览界面
// static void create_camera_screen(void) {
//     ESP_LOGI(UI_TAG, "Creating camera screen");
    
//     if (current_screen) {
//         lv_obj_del(current_screen);
//     }
    
//     current_screen = lv_obj_create(lv_scr_act());
//     lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x000000), LV_PART_MAIN);
//     lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
//     // 标题
//     lv_obj_t *title = lv_label_create(current_screen);
//     lv_label_set_text_static(title, LV_SYMBOL_VIDEO " Camera Preview");
//     lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
//     lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//     lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    
//     // 创建摄像头预览图像对象
//     camera_img = lv_img_create(current_screen);
//     lv_obj_align(camera_img, LV_ALIGN_CENTER, 0, -15);
//     lv_obj_set_style_border_color(camera_img, lv_color_white(), LV_PART_MAIN);
//     lv_obj_set_style_border_width(camera_img, 2, LV_PART_MAIN);
    
//     // 设置默认图像
//     static lv_color_t default_img_data[160 * 120];
//     for (int i = 0; i < 160 * 120; i++) {
//         default_img_data[i] = lv_color_hex(0x333333);
//     }
    
//     static lv_img_dsc_t default_img_dsc = {
//         .header.cf = LV_COLOR_FORMAT_RGB565,
//         .header.w = 160,
//         .header.h = 120,
//         .data_size = 160 * 120 * 2,
//         .data = (const uint8_t*)default_img_data,
//     };
//     lv_img_set_src(camera_img, &default_img_dsc);
    
//     // 状态显示
//     lv_obj_t *status = lv_label_create(current_screen);
//     lv_label_set_text_static(status, "Camera: Initializing...");
//     lv_obj_set_style_text_color(status, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
//     lv_obj_align(status, LV_ALIGN_CENTER, 0, 65);
    
//     // 返回提示
//     lv_obj_t *back_hint = lv_label_create(current_screen);
//     lv_label_set_text_static(back_hint, "● Back");
//     lv_obj_set_style_text_color(back_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
//     lv_obj_align(back_hint, LV_ALIGN_BOTTOM_MID, 0, -5);
    
//     // 启动摄像头预览
//     esp_err_t err = start_camera_preview(camera_img);
//     if (err == ESP_OK) {
//         lv_label_set_text_static(status, "Camera: Live Preview");
//         lv_obj_set_style_text_color(status, lv_color_hex(0x00FF00), LV_PART_MAIN);
//     } else {
//         lv_label_set_text_static(status, "Camera: Start Failed");
//         lv_obj_set_style_text_color(status, lv_color_hex(0xFF0000), LV_PART_MAIN);
        
//         lv_obj_t *error_info = lv_label_create(current_screen);
//         lv_label_set_text_static(error_info, "Please check the camera\nconnection and configuration");
//         lv_obj_set_style_text_color(error_info, lv_color_hex(0xFF6666), LV_PART_MAIN);
//         lv_obj_set_style_text_align(error_info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
//         lv_obj_align(error_info, LV_ALIGN_CENTER, 0, 0);
//     }
// }

// // 菜单项回调函数
// static void wifi_callback(void) {
//     ESP_LOGI(UI_TAG, "Opening WiFi Settings");
//     switch_to_screen(SCREEN_WIFI_SETTINGS);
// }

// static void settings_callback(void) {
//     ESP_LOGI(UI_TAG, "Opening System Settings");
//     switch_to_screen(SCREEN_SYSTEM_SETTINGS);
// }

// static void camera_callback(void) {
//     ESP_LOGI(UI_TAG, "Opening Camera");
//     switch_to_screen(SCREEN_CAMERA_VIEW);
// }

// static void hello_callback(void) {
//     ESP_LOGI(UI_TAG, "Opening Hello World");
//     switch_to_screen(SCREEN_HELLO_WORLD);
// }

// // 菜单项定义
// static const menu_item_t menu_data[MENU_ITEM_COUNT] = {
//     {LV_SYMBOL_WIFI, "WiFi", SCREEN_WIFI_SETTINGS, wifi_callback},
//     {LV_SYMBOL_SETTINGS, "Settings", SCREEN_SYSTEM_SETTINGS, settings_callback},
//     {LV_SYMBOL_VIDEO, "Camera", SCREEN_CAMERA_VIEW, camera_callback},
//     {LV_SYMBOL_HOME, "Test",SCREEN_HELLO_WORLD, hello_callback}
// };

// // 更新菜单选中状态
// static void update_menu_selection(void) {
//     if (active_screen != SCREEN_MAIN_MENU) return;
    
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         if (menu_items[i] == NULL) continue;
        
//         if (i == current_selection) {
//             lv_obj_add_state(menu_items[i], LV_STATE_PRESSED);
//             lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x2196F3), LV_STATE_PRESSED);
//             lv_obj_set_style_text_color(menu_items[i], lv_color_white(), LV_STATE_PRESSED);
//         } else {
//             lv_obj_clear_state(menu_items[i], LV_STATE_PRESSED);
//         }
//     }
//     lv_obj_invalidate(menu_container);
// }

// // 创建单个菜单项
// static lv_obj_t* create_menu_item(lv_obj_t *parent, int index) {
//     if (parent == NULL || index >= MENU_ITEM_COUNT) return NULL;
    
//     lv_obj_t *item = lv_btn_create(parent);
//     if (item == NULL) return NULL;
    
//     lv_obj_set_size(item, ITEM_WIDTH, ITEM_HEIGHT);
//     lv_obj_set_style_bg_color(item, lv_color_hex(0xF5F5F5), LV_PART_MAIN);
//     lv_obj_set_style_border_color(item, lv_color_hex(0xE0E0E0), LV_PART_MAIN);
//     lv_obj_set_style_border_width(item, 1, LV_PART_MAIN);
//     lv_obj_set_style_radius(item, 6, LV_PART_MAIN);
//     lv_obj_set_style_bg_color(item, lv_color_hex(0x2196F3), LV_STATE_PRESSED);
//     lv_obj_set_style_text_color(item, lv_color_white(), LV_STATE_PRESSED);
    
//     lv_obj_t *content = lv_obj_create(item);
//     lv_obj_remove_style_all(content);
//     lv_obj_set_size(content, LV_PCT(100), LV_PCT(100));
//     lv_obj_set_flex_flow(content, LV_FLEX_FLOW_ROW);
//     lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
//     lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    
//     lv_obj_t *icon_label = lv_label_create(content);
//     if (icon_label != NULL) {
//         lv_label_set_text_static(icon_label, menu_data[index].icon);
//         lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_14, LV_PART_MAIN);
//         lv_obj_set_style_text_color(icon_label, lv_color_hex(0x333333), LV_PART_MAIN);
//     }
    
//     lv_obj_t *text_label = lv_label_create(content);
//     if (text_label != NULL) {
//         lv_label_set_text_static(text_label, menu_data[index].label);
//         lv_obj_set_style_text_font(text_label, &lv_font_montserrat_14, LV_PART_MAIN);
//         lv_obj_set_style_text_color(text_label, lv_color_hex(0x333333), LV_PART_MAIN);
//         lv_obj_set_style_pad_left(text_label, 8, LV_PART_MAIN);
//     }
    
//     return item;
// }

// // 创建主菜单
// static void create_main_menu(void) {
//     ESP_LOGI(UI_TAG, "Creating main menu");
    
//     if (current_screen) {
//         lv_obj_del(current_screen);
//         current_screen = NULL;
//     }
    
//     lv_obj_t *scr = lv_scr_act();
//     lv_obj_set_style_bg_color(scr, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    
//     // 标题
//     lv_obj_t *title = lv_label_create(scr);
//     lv_label_set_text_static(title, "Menu");
//     lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
//     lv_obj_set_style_text_color(title, lv_color_hex(0x333333), LV_PART_MAIN);
//     lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);
    
//     // 菜单容器
//     menu_container = lv_obj_create(scr);
//     lv_obj_remove_style_all(menu_container);
//     lv_obj_set_size(menu_container, ITEM_WIDTH + 20, (ITEM_HEIGHT + MENU_SPACING) * MENU_ITEM_COUNT);
//     lv_obj_align(menu_container, LV_ALIGN_CENTER, 0, 5);
//     lv_obj_set_flex_flow(menu_container, LV_FLEX_FLOW_COLUMN);
//     lv_obj_set_flex_align(menu_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
//     lv_obj_set_style_pad_gap(menu_container, MENU_SPACING, LV_PART_MAIN);
//     lv_obj_clear_flag(menu_container, LV_OBJ_FLAG_SCROLLABLE);
    
//     // 创建菜单项
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         menu_items[i] = create_menu_item(menu_container, i);
//     }
    
//     // 底部提示
//     lv_obj_t *hint = lv_label_create(scr);
//     lv_label_set_text_static(hint, "↑↓ Navigate • ● Select");
//     lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, LV_PART_MAIN);
//     lv_obj_set_style_text_color(hint, lv_color_hex(0x666666), LV_PART_MAIN);
//     lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -5);
    
//     current_selection = 0;
//     update_menu_selection();
// }

// static void switch_to_screen(screen_type_t screen_type) {
//     // 如果离开摄像头界面，停止摄像头预览
//     if (active_screen == SCREEN_CAMERA_VIEW && screen_type != SCREEN_CAMERA_VIEW) {
//         stop_camera_preview();
//         camera_img = NULL;
//     }
    
//     active_screen = screen_type;
    
//     switch (screen_type) {
//         case SCREEN_MAIN_MENU:
//             create_main_menu();
//             break;
//         case SCREEN_WIFI_SETTINGS:
//             create_wifi_screen();
//             break;
//         case SCREEN_SYSTEM_SETTINGS:
//             create_settings_screen();
//             break;
//         case SCREEN_CAMERA_VIEW:
//             create_camera_screen();
//             break;
//         case SCREEN_HELLO_WORLD:
//             create_hello_screen();
//             break;
//         default:
//             ESP_LOGE(UI_TAG, "Unknown screen type: %d", screen_type);
//             break;
//     }
// }

// static void go_back_to_main_menu(void) {
//     ESP_LOGI(UI_TAG, "Going back to main menu");
//     switch_to_screen(SCREEN_MAIN_MENU);
// }

// // 公共接口函数
// void ui_init(void) {
//     ESP_LOGI(UI_TAG, "Initializing UI system");
    
//     current_screen = NULL;
//     menu_container = NULL;
//     camera_img = NULL;
//     current_selection = 0;
//     active_screen = SCREEN_MAIN_MENU;
    
//     for (int i = 0; i < MENU_ITEM_COUNT; i++) {
//         menu_items[i] = NULL;
//     }
    
//     create_main_menu();
    
//     ESP_LOGI(UI_TAG, "UI system initialized successfully");
// }

// void ui_handle_button_up(void) {
//     if (active_screen == SCREEN_MAIN_MENU) {
//         current_selection = (current_selection - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
//         ESP_LOGI(UI_TAG, "Button UP - Current selection: %d", current_selection);
//         update_menu_selection();
//     }
// }

// void ui_handle_button_down(void) {
//     if (active_screen == SCREEN_MAIN_MENU) {
//         current_selection = (current_selection + 1) % MENU_ITEM_COUNT;
//         ESP_LOGI(UI_TAG, "Button DOWN - Current selection: %d", current_selection);
//         update_menu_selection();
//     }
// }


// void ui_handle_button_confirm(void) {
//     ESP_LOGI(UI_TAG, "Button CONFIRM pressed on screen: %d", active_screen);
    
//     if (active_screen == SCREEN_MAIN_MENU) {
//         if (current_selection >= 0 && current_selection < MENU_ITEM_COUNT) {
//             if (menu_data[current_selection].callback) {
//                 menu_data[current_selection].callback();
//             }
//         }
//     } else {
//         go_back_to_main_menu();
//     }
// }



#include "lvgl_ui.h"
#include "lvgl.h"
#include <stdio.h>
#include "esp_log.h"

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
#define MENU_ITEM_COUNT 4
#define ITEM_WIDTH 120
#define ITEM_HEIGHT 40
#define MENU_SPACING 10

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
static lv_obj_t *camera_img = NULL;
static lv_obj_t *camera_status_label = NULL;  // 新增：摄像头状态标签
static int current_selection = 0;
static screen_type_t active_screen = SCREEN_MAIN_MENU;
static bool photo_mode = false;  // 新增：拍照模式标志

// 外部函数声明
extern esp_err_t start_camera_preview(lv_obj_t *img_obj);
extern void stop_camera_preview(void);
extern esp_err_t take_photo(void);  // 新增：拍照函数声明

// 前置声明
static void create_main_menu(void);
static void create_wifi_screen(void);
static void create_settings_screen(void);
static void create_hello_screen(void);
static void create_camera_screen(void);
static void switch_to_screen(screen_type_t screen_type);
static void go_back_to_main_menu(void);

// 创建Hello World界面
static void create_hello_screen(void) {
    ESP_LOGI(UI_TAG, "Creating Hello World screen");
    
    if (current_screen) {
        lv_obj_del(current_screen);
    }
    
    current_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(current_screen, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(current_screen, lv_color_hex(0x1E88E5), LV_PART_MAIN);
    lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // 标题
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, "Hello World!");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);
    
    // 内容区域
    lv_obj_t *content = lv_label_create(current_screen);
    lv_label_set_text_static(content, 
        "welcom to use Esp32!\n\n"
        "This is a demo interface\n"
        "display how to create\n"
        "a new user interface.\n\n"
        "Press the confirm key to return to the main menu");
    lv_obj_set_style_text_align(content, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(content, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(content, LV_ALIGN_CENTER, 0, 0);
    
    // 返回提示
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back");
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
    lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // 标题
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, LV_SYMBOL_WIFI " WiFi Settings");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // WiFi状态信息
    lv_obj_t *status = lv_label_create(current_screen);
    lv_label_set_text_static(status, 
        "Status: Connected\n"
        "Network: MyWiFi_Network\n"
        "IP: 192.168.1.100\n"
        "Signal: ▂▄▆█ (Strong)\n\n"
        "Scanning networks...\n"
        "Changing password...\n"
        "Advanced settings...");
    lv_obj_set_style_text_color(status, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(status, LV_ALIGN_CENTER, 0, -10);
    
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back");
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
    lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, LV_SYMBOL_SETTINGS " System Settings");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    lv_obj_t *settings_list = lv_label_create(current_screen);
    lv_label_set_text_static(settings_list,
        "► Screen Brightness\n"
        "► Sleep Time\n"
        "► Language: Chinese\n"
        "► Time Zone: UTC+8\n"
        "► Auto Update: Enabled\n"
        "► Debug Mode: Disabled\n"
        "► Factory Reset\n"
        "► About System");
    lv_obj_set_style_text_color(settings_list, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(settings_list, LV_ALIGN_CENTER, 0, -10);
    
    lv_obj_t *back_hint = lv_label_create(current_screen);
    lv_label_set_text_static(back_hint, "● Back");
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
    lv_obj_clear_flag(current_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // 标题
    lv_obj_t *title = lv_label_create(current_screen);
    lv_label_set_text_static(title, LV_SYMBOL_VIDEO " Camera Preview");
    lv_obj_set_style_text_color(title, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    
    // 创建摄像头预览图像对象
    camera_img = lv_img_create(current_screen);
    lv_obj_align(camera_img, LV_ALIGN_CENTER, 0, -15);
    lv_obj_set_style_border_color(camera_img, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_border_width(camera_img, 2, LV_PART_MAIN);
    
    // 设置默认图像
    static lv_color_t default_img_data[160 * 120];
    for (int i = 0; i < 160 * 120; i++) {
        default_img_data[i] = lv_color_hex(0x333333);
    }
    
    static lv_img_dsc_t default_img_dsc = {
        .header.cf = LV_COLOR_FORMAT_RGB565,
        .header.w = 160,
        .header.h = 120,
        .data_size = 160 * 120 * 2,
        .data = (const uint8_t*)default_img_data,
    };
    lv_img_set_src(camera_img, &default_img_dsc);
    
    // 状态显示
    camera_status_label = lv_label_create(current_screen);
    lv_label_set_text_static(camera_status_label, "Camera: Initializing...");
    lv_obj_set_style_text_color(camera_status_label, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
    lv_obj_align(camera_status_label, LV_ALIGN_CENTER, 0, 65);
    
    // 操作提示 - 修改为支持拍照功能
    lv_obj_t *operation_hint = lv_label_create(current_screen);
    lv_label_set_text_static(operation_hint, "● Take Photo / Back");
    lv_obj_set_style_text_color(operation_hint, lv_color_hex(0xFFEB3B), LV_PART_MAIN);
    lv_obj_align(operation_hint, LV_ALIGN_BOTTOM_MID, 0, -5);
    
    // 重置拍照模式
    photo_mode = false;
    
    // 启动摄像头预览
    esp_err_t err = start_camera_preview(camera_img);
    if (err == ESP_OK) {
        lv_label_set_text_static(camera_status_label, "Camera: Live Preview");
        lv_obj_set_style_text_color(camera_status_label, lv_color_hex(0x00FF00), LV_PART_MAIN);
    } else {
        lv_label_set_text_static(camera_status_label, "Camera: Start Failed");
        lv_obj_set_style_text_color(camera_status_label, lv_color_hex(0xFF0000), LV_PART_MAIN);
        
        lv_obj_t *error_info = lv_label_create(current_screen);
        lv_label_set_text_static(error_info, "Please check the camera\nconnection and configuration");
        lv_obj_set_style_text_color(error_info, lv_color_hex(0xFF6666), LV_PART_MAIN);
        lv_obj_set_style_text_align(error_info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_align(error_info, LV_ALIGN_CENTER, 0, 0);
    }
}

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
    {LV_SYMBOL_HOME, "Test",SCREEN_HELLO_WORLD, hello_callback}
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
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t *icon_label = lv_label_create(content);
    if (icon_label != NULL) {
        lv_label_set_text_static(icon_label, menu_data[index].icon);
        lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_14, LV_PART_MAIN);
        lv_obj_set_style_text_color(icon_label, lv_color_hex(0x333333), LV_PART_MAIN);
    }
    
    lv_obj_t *text_label = lv_label_create(content);
    if (text_label != NULL) {
        lv_label_set_text_static(text_label, menu_data[index].label);
        lv_obj_set_style_text_font(text_label, &lv_font_montserrat_14, LV_PART_MAIN);
        lv_obj_set_style_text_color(text_label, lv_color_hex(0x333333), LV_PART_MAIN);
        lv_obj_set_style_pad_left(text_label, 8, LV_PART_MAIN);
    }
    
    return item;
}

// 创建主菜单
static void create_main_menu(void) {
    ESP_LOGI(UI_TAG, "Creating main menu");
    
    if (current_screen) {
        lv_obj_del(current_screen);
        current_screen = NULL;
    }
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    
    // 标题
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text_static(title, "Menu");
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
    lv_obj_clear_flag(menu_container, LV_OBJ_FLAG_SCROLLABLE);
    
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
    
    current_selection = 0;
    update_menu_selection();
}

static void switch_to_screen(screen_type_t screen_type) {
    // 如果离开摄像头界面，停止摄像头预览
    if (active_screen == SCREEN_CAMERA_VIEW && screen_type != SCREEN_CAMERA_VIEW) {
        stop_camera_preview();
        camera_img = NULL;
        camera_status_label = NULL;
        photo_mode = false;  // 重置拍照模式
    }
    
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

// 拍照功能处理
static void handle_camera_photo(void) {
    ESP_LOGI(UI_TAG, "Taking photo...");
    
    // 更新状态显示
    if (camera_status_label != NULL) {
        lv_label_set_text_static(camera_status_label, "Taking photo...");
        lv_obj_set_style_text_color(camera_status_label, lv_color_hex(0xFFFF00), LV_PART_MAIN);
    }
    
    // 调用拍照函数
    esp_err_t err = take_photo();
    
    // 更新状态显示
    if (camera_status_label != NULL) {
        if (err == ESP_OK) {
            lv_label_set_text_static(camera_status_label, "Photo taken! Check console");
            lv_obj_set_style_text_color(camera_status_label, lv_color_hex(0x00FF00), LV_PART_MAIN);
        } else {
            lv_label_set_text_static(camera_status_label, "Photo failed!");
            lv_obj_set_style_text_color(camera_status_label, lv_color_hex(0xFF0000), LV_PART_MAIN);
        }
    }
    
    // 设置拍照模式标志，下次按键将返回主菜单
    photo_mode = true;
}

// 公共接口函数
void ui_init(void) {
    ESP_LOGI(UI_TAG, "Initializing UI system");
    
    current_screen = NULL;
    menu_container = NULL;
    camera_img = NULL;
    camera_status_label = NULL;
    current_selection = 0;
    active_screen = SCREEN_MAIN_MENU;
    photo_mode = false;
    
    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
        menu_items[i] = NULL;
    }
    
    create_main_menu();
    
    ESP_LOGI(UI_TAG, "UI system initialized successfully");
}

void ui_handle_button_up(void) {
    if (active_screen == SCREEN_MAIN_MENU) {
        current_selection = (current_selection - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
        ESP_LOGI(UI_TAG, "Button UP - Current selection: %d", current_selection);
        update_menu_selection();
    }
}

void ui_handle_button_down(void) {
    if (active_screen == SCREEN_MAIN_MENU) {
        current_selection = (current_selection + 1) % MENU_ITEM_COUNT;
        ESP_LOGI(UI_TAG, "Button DOWN - Current selection: %d", current_selection);
        update_menu_selection();
    }
}

void ui_handle_button_confirm(void) {
    ESP_LOGI(UI_TAG, "Button CONFIRM pressed on screen: %d", active_screen);
    
    if (active_screen == SCREEN_MAIN_MENU) {
        // 主菜单中的确认键处理
        if (current_selection >= 0 && current_selection < MENU_ITEM_COUNT) {
            if (menu_data[current_selection].callback) {
                menu_data[current_selection].callback();
            }
        }
    } else if (active_screen == SCREEN_CAMERA_VIEW) {
        // 摄像头界面中的确认键处理
        if (!photo_mode) {
            // 第一次按键：拍照
            handle_camera_photo();
        } else {
            // 第二次按键：返回主菜单
            go_back_to_main_menu();
        }
    } else {
        // 其他界面中的确认键处理：返回主菜单
        go_back_to_main_menu();
    }
}