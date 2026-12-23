#include "spi_slave.h"
#include "config.h"
#include "types.h"
#include <string.h>
#include "driver/spi_slave.h"
#include "esp_log.h"
#include "cJSON.h"
#include "freertos/task.h"

static const char *TAG = "SPI_SLAVE";

WORD_ALIGNED_ATTR uint8_t slave_rx_buffer[128];

static QueueHandle_t app_event_queue = NULL;

void spi_slave_init(void)
{
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    spi_slave_interface_config_t slvcfg = {
        .mode = 0,
        .spics_io_num = PIN_NUM_CS,
        .queue_size = 3,
        .flags = 0,
    };

    ESP_ERROR_CHECK(spi_slave_initialize(SPI_SLAVE_HOST, &buscfg, &slvcfg,
                                         SPI_DMA_CH_AUTO));
    ESP_LOGI(TAG, "SPI Slave initialized");
}

static void spi_slave_task(void *pvParameter)
{
    spi_slave_transaction_t t;

    while (1) {
        memset(slave_rx_buffer, 0, sizeof(slave_rx_buffer));
        memset(&t, 0, sizeof(t));
        t.length = sizeof(slave_rx_buffer) * 8;
        t.rx_buffer = slave_rx_buffer;

        if (spi_slave_transmit(SPI_SLAVE_HOST, &t, portMAX_DELAY) != ESP_OK)
            continue;
        if (t.trans_len == 0)
            continue;

        cJSON *root = cJSON_Parse((const char *)slave_rx_buffer);
        if (!root)
            continue;

        cJSON *cmd_obj = cJSON_GetObjectItemCaseSensitive(root, "cmd");
        if (!cJSON_IsString(cmd_obj)) {
            cJSON_Delete(root);
            continue;
        }

        const char *cmd_str = cmd_obj->valuestring;
        app_event_t event = {.event_id = APP_EVENT_UNKNOWN};

        if (strcmp(cmd_str, "cam_on") == 0) {
            event.event_id = APP_EVENT_CAM_ON;
        }
        else if (strcmp(cmd_str, "cam_off") == 0) {
            event.event_id = APP_EVENT_CAM_OFF;
        }
        else if (strcmp(cmd_str, "prepare_photo") == 0) {
            event.event_id = APP_EVENT_PREPARE_PHOTO;
        }
        else if (strcmp(cmd_str, "take_photo") == 0) {
            event.event_id = APP_EVENT_CAPTURE_PHOTO;
        }
        else if (strcmp(cmd_str, "show_notify") == 0) {
            event.event_id = APP_EVENT_SHOW_NOTIFICATION;
            cJSON *title = cJSON_GetObjectItemCaseSensitive(root, "title");
            cJSON *message = cJSON_GetObjectItemCaseSensitive(root, "message");
            if (cJSON_IsString(title) && cJSON_IsString(message)) {
                strncpy(event.data.notification.title, title->valuestring, 31);
                event.data.notification.title[31] = '\0';
                strncpy(event.data.notification.message, message->valuestring, 63);
                event.data.notification.message[63] = '\0';
            }
        }
        else if (strcmp(cmd_str, "hide_notify") == 0) {
            event.event_id = APP_EVENT_HIDE_NOTIFICATION;
        }
        else if (strcmp(cmd_str, "set_battery") == 0) {
            event.event_id = APP_EVENT_SET_BATTERY;
            cJSON *level = cJSON_GetObjectItemCaseSensitive(root, "level");
            if (cJSON_IsNumber(level)) {
                event.data.battery_level = (uint8_t)level->valueint;
            }
        }

        if (event.event_id != APP_EVENT_UNKNOWN) {
            xQueueSend(app_event_queue, &event, pdMS_TO_TICKS(100));
        }

        cJSON_Delete(root);
    }
}

void spi_slave_task_start(QueueHandle_t event_queue)
{
    app_event_queue = event_queue;
    xTaskCreate(spi_slave_task, "spi_slave", 4096, NULL, 10, NULL);
}
