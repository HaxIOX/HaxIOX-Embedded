#include "camera.h"
#include "config.h"
#include "sd_card.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "esp_camera.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_psram.h"
#include "freertos/task.h"

static const char *TAG = "CAMERA";

static TaskHandle_t camera_task_handle = NULL;
static bool camera_initialized = false;
static bool camera_running = false;
static SemaphoreHandle_t camera_mutex = NULL;
static volatile bool photo_capture_in_progress = false;

static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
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
    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,
    .pixel_format = PIXFORMAT_RGB565,
    .frame_size = FRAMESIZE_QVGA,
    .jpeg_quality = 12,
    .fb_count = 2,
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_LATEST,
    .sccb_i2c_port = 1,
};

void camera_sync_init(void)
{
    camera_mutex = xSemaphoreCreateMutex();
    ESP_LOGI(TAG, "Camera synchronization initialized");
}

esp_err_t init_camera(void)
{
    if (camera_initialized) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing camera (RGB565 optimized)");

    if (!esp_psram_is_initialized()) {
        ESP_LOGE(TAG, "PSRAM required for camera");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "PSRAM size: %zu bytes", esp_psram_get_size());

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: %s", esp_err_to_name(err));
        return err;
    }

    camera_fb_t *test_fb = esp_camera_fb_get();
    if (!test_fb) {
        ESP_LOGE(TAG, "Failed to capture test frame");
        esp_camera_deinit();
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Camera initialized: %dx%d RGB565", test_fb->width, test_fb->height);
    esp_camera_fb_return(test_fb);

    init_color_lookup_table();

    camera_initialized = true;
    return ESP_OK;
}

esp_err_t take_photo(void)
{
    if (!camera_initialized) {
        ESP_LOGE(TAG, "Camera not initialized");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Taking photo (RGB565 -> JPEG)");

    photo_capture_in_progress = true;
    vTaskDelay(pdMS_TO_TICKS(100));

    if (xSemaphoreTake(camera_mutex, pdMS_TO_TICKS(2000)) != pdTRUE) {
        ESP_LOGE(TAG, "Cannot acquire camera mutex");
        photo_capture_in_progress = false;
        return ESP_FAIL;
    }

    esp_err_t result = ESP_FAIL;

    for (int i = 0; i < 2; i++) {
        camera_fb_t *discard_fb = esp_camera_fb_get();
        if (discard_fb) {
            esp_camera_fb_return(discard_fb);
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "Failed to capture frame");
        goto cleanup;
    }

    if (fb->format != PIXFORMAT_RGB565) {
        ESP_LOGE(TAG, "Wrong format: %d", fb->format);
        esp_camera_fb_return(fb);
        goto cleanup;
    }

    ESP_LOGI(TAG, "Captured RGB565 frame: %dx%d (%zu bytes)",
             fb->width, fb->height, fb->len);

    uint8_t *jpg_buf = NULL;
    size_t jpg_len = 0;

    bool jpeg_ok = frame2jpg(fb, JPEG_QUALITY, &jpg_buf, &jpg_len);
    esp_camera_fb_return(fb);

    if (!jpeg_ok || !jpg_buf || jpg_len == 0) {
        ESP_LOGE(TAG, "JPEG compression failed");
        if (jpg_buf) free(jpg_buf);
        goto cleanup;
    }

    ESP_LOGI(TAG, "JPEG compressed: %zu bytes", jpg_len);

    if (save_photo_to_sd(jpg_buf, jpg_len) == ESP_OK) {
        ESP_LOGI(TAG, "Photo saved successfully");
        result = ESP_OK;
    } else {
        ESP_LOGE(TAG, "Failed to save photo");
    }

    free(jpg_buf);

cleanup:
    xSemaphoreGive(camera_mutex);
    photo_capture_in_progress = false;
    return result;
}

static void camera_display_task(void *pvParameter)
{
    ESP_LOGI(TAG, "Camera preview task started");

    uint16_t *scaled_buffer = get_scaled_buffer();
    if (!scaled_buffer) {
        scaled_buffer = (uint16_t *)heap_caps_aligned_alloc(
            4,
            LCD_H_RES * LCD_V_RES * sizeof(uint16_t),
            MALLOC_CAP_DMA | MALLOC_CAP_SPIRAM
        );

        if (!scaled_buffer) {
            ESP_LOGE(TAG, "Failed to allocate display buffer");
            goto task_exit;
        }
        set_scaled_buffer(scaled_buffer);
    }

    uint32_t frame_count = 0;
    int64_t last_fps_time = esp_timer_get_time();

    uint32_t mutex_fail_count = 0;
    uint32_t camera_fail_count = 0;
    int64_t total_capture_time = 0;
    int64_t total_scale_time = 0;
    int64_t total_lvgl_time = 0;

    uint32_t skip_frame_counter = 0;
    const uint32_t SKIP_EVERY_N_FRAMES = 1;

    while (camera_running) {
        int64_t frame_start = esp_timer_get_time();

        if (photo_capture_in_progress) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        int64_t mutex_start = esp_timer_get_time();
        if (xSemaphoreTake(camera_mutex, pdMS_TO_TICKS(50)) != pdTRUE) {
            mutex_fail_count++;
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }

        int64_t capture_start = esp_timer_get_time();
        camera_fb_t *fb = esp_camera_fb_get();
        int64_t capture_time = esp_timer_get_time() - capture_start;

        if (!fb) {
            camera_fail_count++;
            xSemaphoreGive(camera_mutex);
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        if (fb->format != PIXFORMAT_RGB565 ||
            fb->len != fb->width * fb->height * 2) {
            esp_camera_fb_return(fb);
            xSemaphoreGive(camera_mutex);
            continue;
        }

        int64_t scale_start = esp_timer_get_time();
        int src_width = fb->width;
        int src_height = fb->height;
        uint16_t *src_pixels = (uint16_t *)fb->buf;

        uint32_t x_ratio_fixed = ((uint32_t)src_width << 16) / LCD_H_RES;
        uint32_t y_ratio_fixed = ((uint32_t)src_height << 16) / LCD_V_RES;

        for (int y = 0; y < LCD_V_RES; y++) {
            int src_y = (y * y_ratio_fixed) >> 16;
            if (src_y >= src_height) src_y = src_height - 1;
            int src_y_flipped = src_height - 1 - src_y;

            const uint16_t *src_row = &src_pixels[src_y_flipped * src_width];
            uint16_t *dst_row = &scaled_buffer[y * LCD_H_RES];

            for (int x = 0; x < LCD_H_RES; x++) {
                int src_x = (x * x_ratio_fixed) >> 16;
                if (src_x >= src_width) src_x = src_width - 1;
                int src_x_flipped = src_width - 1 - src_x;

                dst_row[x] = get_color_lut_value(src_row[src_x_flipped]);
            }
        }
        int64_t scale_time = esp_timer_get_time() - scale_start;

        esp_camera_fb_return(fb);
        xSemaphoreGive(camera_mutex);

        skip_frame_counter++;
        bool should_update_lvgl = (skip_frame_counter % SKIP_EVERY_N_FRAMES == 0);

        int64_t lvgl_time = 0;
        if (should_update_lvgl) {
            int64_t lvgl_start = esp_timer_get_time();
            acquire_lvgl_lock();
            lv_obj_t *camera_img = get_camera_img();
            if (camera_img != NULL && !lv_obj_has_flag(camera_img, LV_OBJ_FLAG_HIDDEN)) {
                lv_img_dsc_t *img_dsc = get_camera_img_dsc();
                img_dsc->header.cf = LV_COLOR_FORMAT_RGB565;
                img_dsc->header.w = LCD_H_RES;
                img_dsc->header.h = LCD_V_RES;
                img_dsc->data_size = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);
                img_dsc->data = (const uint8_t *)scaled_buffer;
                lv_img_set_src(camera_img, img_dsc);

                lv_obj_invalidate(camera_img);
            }
            release_lvgl_lock();
            lvgl_time = esp_timer_get_time() - lvgl_start;
            total_lvgl_time += lvgl_time;
        }

        total_capture_time += capture_time;
        total_scale_time += scale_time;
        total_lvgl_time += lvgl_time;

        frame_count++;
        int64_t now = esp_timer_get_time();
        if (now - last_fps_time >= 1000000) {
            float fps = frame_count * 1000000.0f / (now - last_fps_time);

            if (frame_count > 0) {
                float avg_capture = total_capture_time / (float)frame_count / 1000.0f;
                float avg_scale = total_scale_time / (float)frame_count / 1000.0f;
                float avg_lvgl = total_lvgl_time / (float)frame_count / 1000.0f;
                float total_frame_time = (avg_capture + avg_scale + avg_lvgl);

                ESP_LOGI(TAG, "Performance Report");
                ESP_LOGI(TAG, "FPS: %.1f | Frame time: %.1fms", fps, total_frame_time);
                ESP_LOGI(TAG, "  Capture: %.1fms (%.0f%%) | Scale: %.1fms (%.0f%%) | LVGL: %.1fms (%.0f%%)",
                         avg_capture, avg_capture/total_frame_time*100,
                         avg_scale, avg_scale/total_frame_time*100,
                         avg_lvgl, avg_lvgl/total_frame_time*100);
                ESP_LOGI(TAG, "Fails: Mutex=%lu Camera=%lu | Heap: %lu bytes",
                         mutex_fail_count, camera_fail_count, esp_get_free_heap_size());

                if (avg_capture > 30.0f) {
                    ESP_LOGW(TAG, "Camera capture slow! Consider lower resolution");
                }
                if (avg_scale > 15.0f) {
                    ESP_LOGW(TAG, "Scaling slow! LUT may not be working");
                }
                if (avg_lvgl > 10.0f) {
                    ESP_LOGW(TAG, "LVGL update slow! Try skipping frames");
                }
                if (mutex_fail_count > 5) {
                    ESP_LOGW(TAG, "Mutex contention detected!");
                }
            } else {
                ESP_LOGI(TAG, "FPS: %.1f", fps);
            }

            frame_count = 0;
            last_fps_time = now;
            mutex_fail_count = 0;
            camera_fail_count = 0;
            total_capture_time = 0;
            total_scale_time = 0;
            total_lvgl_time = 0;
        }

        int64_t frame_time = esp_timer_get_time() - frame_start;
        int64_t target_frame_time = 50000;
        int64_t sleep_time = target_frame_time - frame_time;

        if (sleep_time > 1000) {
            vTaskDelay(pdMS_TO_TICKS(sleep_time / 1000));
        } else if (sleep_time < 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }

task_exit:
    if (scaled_buffer) {
        free(scaled_buffer);
        set_scaled_buffer(NULL);
    }
    camera_task_handle = NULL;
    vTaskDelete(NULL);
}

esp_err_t start_camera_preview(lv_obj_t *img_obj)
{
    if (!camera_initialized) {
        if (init_camera() != ESP_OK)
            return ESP_FAIL;
    }

    set_camera_img(img_obj);

    if (!camera_running) {
        camera_running = true;

        BaseType_t result = xTaskCreatePinnedToCore(
            camera_display_task,
            "cam_preview",
            6144,
            NULL,
            6,
            &camera_task_handle,
            1
        );

        if (result != pdTRUE) {
            camera_running = false;
            return ESP_FAIL;
        }

        ESP_LOGI(TAG, "Camera preview started on CPU1");
    }
    return ESP_OK;
}

void stop_camera_preview(void)
{
    if (camera_running) {
        camera_running = false;
        if (camera_task_handle) {
            vTaskDelay(pdMS_TO_TICKS(200));
        }
        ESP_LOGI(TAG, "Camera preview stopped");
    }
}

SemaphoreHandle_t get_camera_mutex(void)
{
    return camera_mutex;
}

bool is_photo_capture_in_progress(void)
{
    return photo_capture_in_progress;
}

void set_photo_capture_in_progress(bool value)
{
    photo_capture_in_progress = value;
}
