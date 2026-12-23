#ifndef CAMERA_H
#define CAMERA_H

#include "esp_err.h"
#include "lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

void camera_sync_init(void);
esp_err_t init_camera(void);
esp_err_t start_camera_preview(lv_obj_t *img_obj);
void stop_camera_preview(void);
esp_err_t take_photo(void);

SemaphoreHandle_t get_camera_mutex(void);
bool is_photo_capture_in_progress(void);
void set_photo_capture_in_progress(bool value);

#endif // CAMERA_H
