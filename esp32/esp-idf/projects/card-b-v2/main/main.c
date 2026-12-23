#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "config.h"
#include "types.h"
#include "camera.h"
#include "ui.h"
#include "display.h"
#include "sd_card.h"
#include "spi_slave.h"
#include "event_handler.h"

static const char *TAG = "CAM_APP";

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Camera System [OPTIMIZED]");
    ESP_LOGI(TAG, "Free heap: %" PRIu32 " bytes", esp_get_free_heap_size());

    camera_sync_init();

    QueueHandle_t app_event_queue = xQueueCreate(10, sizeof(app_event_t));
    if (!app_event_queue) {
        ESP_LOGE(TAG, "Failed to create event queue");
        return;
    }

    ESP_ERROR_CHECK(display_init());

    ESP_LOGI(TAG, "Initializing SD card");
    if (sd_card_init() != ESP_OK) {
        ESP_LOGW(TAG, "SD card not available - photos cannot be saved");
    }

    ESP_LOGI(TAG, "Initializing SPI slave");
    spi_slave_init();

    spi_slave_task_start(app_event_queue);
    event_handler_task_start(app_event_queue);

    ESP_LOGI(TAG, "System Ready [OPTIMIZED]");
    ESP_LOGI(TAG, "Performance improvements:");
    ESP_LOGI(TAG, "  - Color LUT: O(1) lookup instead of 5 operations");
    ESP_LOGI(TAG, "  - Fixed-point math: No float operations");
    ESP_LOGI(TAG, "  - Hardware color inversion");
    ESP_LOGI(TAG, "  - CPU affinity: Camera->CPU1, LVGL->CPU0");
    ESP_LOGI(TAG, "Expected FPS: 20-25 (vs. original 5-8)");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGI(TAG, "Status: %" PRIu32 " photos saved, heap: %" PRIu32,
                 get_photo_counter(), esp_get_free_heap_size());
    }
}
