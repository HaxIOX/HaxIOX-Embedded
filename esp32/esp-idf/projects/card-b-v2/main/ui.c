#include "ui.h"
#include "config.h"
#include <stdlib.h>
#include "esp_log.h"
#include "esp_psram.h"
#include "lvgl.h"
#include "esp_heap_caps.h"

LV_FONT_DECLARE(ChironHeiHK_26);

static const char *TAG = "UI";

#define BATTERY_LOW_THRESHOLD 20

static uint16_t *color_lut = NULL;
static bool lut_initialized = false;
static uint16_t *scaled_buffer = NULL;
static lv_obj_t *camera_img = NULL;
static lv_img_dsc_t camera_img_dsc;
static lv_obj_t *notification_label = NULL;
static _lock_t lvgl_api_lock;

static lv_obj_t *g_notification_box = NULL;
static lv_obj_t *g_title_label = NULL;
static lv_obj_t *g_message_label = NULL;
static lv_obj_t *g_battery_bar = NULL;

void init_color_lookup_table(void)
{
    if (lut_initialized)
        return;

    size_t sz = 65536 * sizeof(uint16_t);

#if CONFIG_SPIRAM // 只有启用了 PSRAM 才尝试放到外部 RAM
    color_lut = (uint16_t *)heap_caps_malloc(sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (color_lut == NULL)
    {
        // 回退到内部内存，避免因外部 RAM 不可用导致失败
        color_lut = (uint16_t *)heap_caps_malloc(sz, MALLOC_CAP_DEFAULT);
    }
#else
    color_lut = (uint16_t *)heap_caps_malloc(sz, MALLOC_CAP_DEFAULT);
#endif

    assert(color_lut && "color_lut allocation failed");

    // ESP_LOGI(TAG, "Initializing color lookup table (64KB)");

    // color_lut = (uint16_t *)heap_caps_malloc(65536 * sizeof(uint16_t),
    //                                          MALLOC_CAP_SPIRAM);
    // if (!color_lut) {
    //     ESP_LOGE(TAG, "Failed to allocate LUT");
    //     return;
    // }

    for (uint32_t i = 0; i < 65536; i++)
    {
        uint16_t pixel = (uint16_t)i;

        uint16_t swapped = ((pixel & 0xFF) << 8) | ((pixel & 0xFF00) >> 8);

        uint16_t r = (swapped >> 11) & 0x1F;
        uint16_t g = (swapped >> 5) & 0x3F;
        uint16_t b = swapped & 0x1F;

        color_lut[i] = (b << 11) | (g << 5) | r;
    }

    lut_initialized = true;
    ESP_LOGI(TAG, "LUT initialized");
}

uint16_t get_color_lut_value(uint16_t index)
{
    if (lut_initialized && color_lut)
    {
        return color_lut[index];
    }
    return 0;
}

bool is_lut_initialized(void)
{
    return lut_initialized;
}

void ui_init(void)
{
    lv_obj_t *label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "Camera System Ready\n[OPTIMIZED VERSION]");
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 10);
}

void show_photo_notification(bool show)
{
    _lock_acquire(&lvgl_api_lock);
    if (show && !notification_label)
    {
        notification_label = lv_label_create(lv_screen_active());
        lv_label_set_text(notification_label, "Prepare to take photo...");
        lv_obj_set_style_bg_color(notification_label,
                                  lv_palette_main(LV_PALETTE_BLUE), 0);
        lv_obj_set_style_bg_opa(notification_label, LV_OPA_70, 0);
        lv_obj_set_style_text_color(notification_label, lv_color_white(), 0);
        lv_obj_set_style_pad_all(notification_label, 10, 0);
        lv_obj_align(notification_label, LV_ALIGN_CENTER, 0, 0);
    }
    else if (!show && notification_label)
    {
        lv_obj_del(notification_label);
        notification_label = NULL;
    }
    _lock_release(&lvgl_api_lock);
}

lv_obj_t *get_camera_img(void)
{
    return camera_img;
}

void set_camera_img(lv_obj_t *img)
{
    camera_img = img;
}

lv_img_dsc_t *get_camera_img_dsc(void)
{
    return &camera_img_dsc;
}

uint16_t *get_scaled_buffer(void)
{
    return scaled_buffer;
}

void set_scaled_buffer(uint16_t *buffer)
{
    scaled_buffer = buffer;
}

void acquire_lvgl_lock(void)
{
    _lock_acquire(&lvgl_api_lock);
}

void release_lvgl_lock(void)
{
    _lock_release(&lvgl_api_lock);
}

void create_notification_ui(void)
{
    if (g_notification_box != NULL) return;

    lv_obj_t *scr = lv_screen_active();

    lv_obj_t *box = lv_obj_create(scr);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LCD_H_RES, LCD_V_RES);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(box, LV_OPA_100, LV_PART_MAIN);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(box, 0, 0);

    g_title_label = lv_label_create(box);
    lv_obj_set_style_text_color(g_title_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(g_title_label, &ChironHeiHK_26, LV_PART_MAIN);
    lv_label_set_text(g_title_label, "");
    lv_obj_set_pos(g_title_label, 5, 30);
    lv_obj_set_width(g_title_label, 125);
    lv_label_set_long_mode(g_title_label, LV_LABEL_LONG_WRAP);

    g_message_label = lv_label_create(box);
    lv_obj_set_style_text_color(g_message_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(g_message_label, &ChironHeiHK_26, LV_PART_MAIN);
    lv_label_set_text(g_message_label, "");
    lv_obj_set_pos(g_message_label, 5, 110);
    lv_obj_set_width(g_message_label, 125);
    lv_label_set_long_mode(g_message_label, LV_LABEL_LONG_WRAP);

    g_battery_bar = lv_bar_create(box);
    lv_obj_set_size(g_battery_bar, 24, 12);
    lv_obj_align(g_battery_bar, LV_ALIGN_TOP_RIGHT, -5, 5);
    lv_bar_set_range(g_battery_bar, 0, 100);
    lv_bar_set_value(g_battery_bar, 100, LV_ANIM_OFF);

    lv_obj_set_style_bg_color(g_battery_bar, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_radius(g_battery_bar, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(g_battery_bar, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(g_battery_bar, 1, LV_PART_MAIN);
    lv_obj_set_style_pad_all(g_battery_bar, 2, LV_PART_MAIN);

    lv_obj_set_style_bg_color(g_battery_bar, lv_color_hex(0xFFFFFF), LV_PART_INDICATOR);
    lv_obj_set_style_radius(g_battery_bar, 2, LV_PART_INDICATOR);

    g_notification_box = box;
    lv_obj_add_flag(g_notification_box, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(g_notification_box);

    ESP_LOGI(TAG, "Notification UI created");
}

void show_notification(const char *title, const char *message)
{
    if (!title || !message) return;

    _lock_acquire(&lvgl_api_lock);
    if (g_notification_box == NULL) {
        create_notification_ui();
    }
    lv_label_set_text(g_title_label, title);
    lv_label_set_text(g_message_label, message);
    lv_obj_clear_flag(g_notification_box, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(g_notification_box);
    lv_obj_invalidate(g_notification_box);
    lv_obj_t *camera_obj = get_camera_img();
    if (camera_obj) {
        lv_obj_add_flag(camera_obj, LV_OBJ_FLAG_HIDDEN);
        lv_obj_invalidate(camera_obj);
    }
    _lock_release(&lvgl_api_lock);

    ESP_LOGI(TAG, "Show notification: [%s] %s", title, message);
}

void hide_notification(void)
{
    _lock_acquire(&lvgl_api_lock);
    if (g_notification_box != NULL) {
        lv_obj_add_flag(g_notification_box, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_t *camera_obj = get_camera_img();
    if (camera_obj) {
        lv_obj_clear_flag(camera_obj, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(camera_obj);
        lv_obj_invalidate(camera_obj);
    }
    _lock_release(&lvgl_api_lock);

    ESP_LOGI(TAG, "Notification hidden");
}

void set_battery_level(uint8_t percentage)
{
    lv_color_t indicator_color;

    if (percentage <= BATTERY_LOW_THRESHOLD) {
        indicator_color = lv_color_hex(0xF44336);
    } else {
        indicator_color = lv_color_hex(0xFFFFFF);
    }

    _lock_acquire(&lvgl_api_lock);
    if (g_battery_bar) {
        lv_bar_set_value(g_battery_bar, percentage, LV_ANIM_ON);
        lv_obj_set_style_bg_color(g_battery_bar, indicator_color, LV_PART_INDICATOR);
    }
    _lock_release(&lvgl_api_lock);
}
