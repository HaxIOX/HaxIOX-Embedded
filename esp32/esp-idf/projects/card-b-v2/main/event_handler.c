#include "event_handler.h"
#include "types.h"
#include "config.h"
#include "camera.h"
#include "ui.h"
#include "esp_log.h"
#include "freertos/task.h"

static const char *TAG = "EVENT_HANDLER";

static QueueHandle_t app_event_queue = NULL;

static void app_event_handler_task(void *pvParameter)
{
    app_event_t received_event;

    while (1) {
        if (xQueueReceive(app_event_queue, &received_event, portMAX_DELAY)) {
            switch (received_event.event_id) {
                case APP_EVENT_CAM_ON:
                    ESP_LOGI(TAG, "Command: CAM_ON");
                    acquire_lvgl_lock();
                    if (!get_camera_img()) {
                        lv_obj_t *img = lv_img_create(lv_screen_active());
                        lv_obj_set_size(img, LCD_H_RES, LCD_V_RES);
                        lv_obj_center(img);
                        set_camera_img(img);
                    }
                    release_lvgl_lock();
                    start_camera_preview(get_camera_img());
                    break;

                case APP_EVENT_CAM_OFF:
                    ESP_LOGI(TAG, "Command: CAM_OFF");
                    stop_camera_preview();
                    acquire_lvgl_lock();
                    if (get_camera_img()) {
                        lv_obj_del(get_camera_img());
                        set_camera_img(NULL);
                    }
                    release_lvgl_lock();
                    break;

                case APP_EVENT_PREPARE_PHOTO:
                    ESP_LOGI(TAG, "Command: PREPARE_PHOTO");
                    show_photo_notification(true);
                    break;

                case APP_EVENT_CAPTURE_PHOTO:
                    ESP_LOGI(TAG, "Command: CAPTURE_PHOTO");
                    show_photo_notification(false);
                    take_photo();
                    break;

                case APP_EVENT_SHOW_NOTIFICATION:
                    ESP_LOGI(TAG, "Command: SHOW_NOTIFICATION [%s] %s",
                             received_event.data.notification.title,
                             received_event.data.notification.message);
                    show_notification(received_event.data.notification.title,
                                    received_event.data.notification.message);
                    break;

                case APP_EVENT_HIDE_NOTIFICATION:
                    ESP_LOGI(TAG, "Command: HIDE_NOTIFICATION");
                    hide_notification();
                    break;

                case APP_EVENT_SET_BATTERY:
                    ESP_LOGI(TAG, "Command: SET_BATTERY level=%d%%",
                             received_event.data.battery_level);
                    set_battery_level(received_event.data.battery_level);
                    break;

                default:
                    break;
            }
        }
    }
}

void event_handler_task_start(QueueHandle_t event_queue)
{
    app_event_queue = event_queue;
    xTaskCreate(app_event_handler_task, "event_handler", 4096, NULL, 9, NULL);
}
