#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

void init_color_lookup_table(void);
uint16_t get_color_lut_value(uint16_t index);
bool is_lut_initialized(void);

void ui_init(void);
void show_photo_notification(bool show);

void create_notification_ui(void);
void show_notification(const char *title, const char *message);
void hide_notification(void);
void set_battery_level(uint8_t percentage);

lv_obj_t* get_camera_img(void);
void set_camera_img(lv_obj_t *img);
lv_img_dsc_t* get_camera_img_dsc(void);
uint16_t* get_scaled_buffer(void);
void set_scaled_buffer(uint16_t *buffer);

void acquire_lvgl_lock(void);
void release_lvgl_lock(void);

#endif // UI_H
