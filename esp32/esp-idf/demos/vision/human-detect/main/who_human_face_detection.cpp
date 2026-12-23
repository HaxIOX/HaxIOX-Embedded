#include "who_human_face_detection.hpp"
#include "esp_log.h"
#include "esp_camera.h"
#include "dl_image.hpp"
#include "human_face_detect_msr01.hpp"
#include "human_face_detect_mnp01.hpp"
#include "who_ai_utils.hpp"
#include "esp32_s3_szp.h"

// panel_handle
extern esp_lcd_panel_handle_t panel_handle;

static const char *TAG = "human_face_detection";

static QueueHandle_t xQueueLCDFrame = NULL; 
static QueueHandle_t xQueueAIFrame = NULL;

static bool gEvent = true;

static void task_process_ai(void *arg)
{
    camera_fb_t *frame = NULL;
    HumanFaceDetectMSR01 detector(0.25F, 0.25F, 10, 0.25F);
    HumanFaceDetectMNP01 detector2(0.4F, 0.25F, 10);

    ESP_LOGI(TAG, "AI task started, waiting for frames...");

    while (true)
    {
        // 从摄像头队列中接收帧
        if (xQueueReceive(xQueueAIFrame, &frame, portMAX_DELAY))
        {
            // 人脸检测的核心部分
            std::list<dl::detect::result_t> detect_candidates = detector.infer((uint16_t *)frame->buf, {(int)frame->height, (int)frame->width, 3});
            std::list<dl::detect::result_t> detect_results = detector2.infer((uint16_t *)frame->buf, {(int)frame->height, (int)frame->width, 3}, detect_candidates);

            if (detect_results.size() > 0)
            {
                ESP_LOGI(TAG, "Face(s) detected! Processing image for display.");
                // 在图像数据上绘制检测框
                draw_detection_result((uint16_t *)frame->buf, frame->height, frame->width, detect_results);
                print_detection_result(detect_results);
            } else {
            }

            if (xQueueLCDFrame)
            {
                xQueueSend(xQueueLCDFrame, &frame, portMAX_DELAY);
            }
            else
            {

                esp_camera_fb_return(frame);
            }
        }
    }
}


// lcd处理任务
static void task_process_lcd(void *arg)
{
    camera_fb_t *frame = NULL;
    
    // const int LCD_H_RES = 135;
    // const int LCD_V_RES = 240;
    
    static uint16_t *scaled_buffer = NULL;
    if (!scaled_buffer) {
        scaled_buffer = (uint16_t*)heap_caps_malloc(LCD_H_RES * LCD_V_RES * 2, MALLOC_CAP_DMA | MALLOC_CAP_SPIRAM);
        if (!scaled_buffer) {
            ESP_LOGE(TAG, "Failed to allocate scaled buffer!");
            vTaskDelay(portMAX_DELAY);
        }
    }

    ESP_LOGI(TAG, "LCD task started, waiting for frames...");

    while (true)
    {
        // 从AI队列中接收帧
        if (xQueueReceive(xQueueLCDFrame, &frame, portMAX_DELAY))
        {
            // ESP_LOGI(TAG, "LCD task received a frame, preparing to draw.");
            
            // 简单的最近邻缩放
            uint16_t *src_pixels = (uint16_t *)frame->buf;
            float x_ratio = (float)frame->width / (float)LCD_H_RES;
            
            for (int y = 0; y < LCD_V_RES; y++) {
                for (int x = 0; x < LCD_H_RES; x++) {
                    int src_x = (int)(x * x_ratio);
                    if (src_x >= frame->width) src_x = frame->width - 1;
                    
                    uint16_t pixel = src_pixels[y * frame->width + src_x];
                    scaled_buffer[y * LCD_H_RES + x] = pixel;
                }
            }

            // 将缩放后的图像绘制到LCD
            esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, LCD_H_RES, LCD_V_RES, scaled_buffer);
            
            // 归还帧缓冲区
            esp_camera_fb_return(frame);
            // ESP_LOGI(TAG, "Frame drawn and returned.");
        }
    }
}

// 摄像头处理任务
static void task_process_camera(void *arg)
{
    ESP_LOGI(TAG, "Camera task started, capturing frames...");
    while (true)
    {
        camera_fb_t *frame = esp_camera_fb_get();
        if (frame) {
            // ESP_LOGI(TAG, "Camera captured a frame, sending to AI queue.");
            xQueueSend(xQueueAIFrame, &frame, portMAX_DELAY);
        } else {
            ESP_LOGE(TAG, "Camera captured failed, received NULL frame.");
        }
    }
}

// 人脸检测主函数
void app_camera_ai_lcd(void)
{
    xQueueLCDFrame = xQueueCreate(2, sizeof(camera_fb_t *));
    xQueueAIFrame = xQueueCreate(2, sizeof(camera_fb_t *));

    ESP_LOGI(TAG, "Creating camera, AI, and LCD tasks...");
    xTaskCreatePinnedToCore(task_process_camera, "task_process_camera", 3 * 1024, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(task_process_lcd, "task_process_lcd", 4 * 1024, NULL, 5, NULL, 0);
    xTaskCreatePinnedToCore(task_process_ai, "task_process_ai", 4 * 1024, NULL, 5, NULL, 0);
}