#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <memory>     // [修改] 新增: Required for std::unique_ptr

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"

#include "driver/uart.h"
#include "driver/gpio.h"

#include "usb/cdc_acm_host.h"
#include "usb/vcp_ch34x.hpp"
#include "usb/vcp_cp210x.hpp"
#include "usb/vcp_ftdi.hpp"
#include "usb/vcp.hpp"
#include "usb/usb_host.h"

using namespace esp_usb;

// --- Configuration Defines ---
#define EXAMPLE_BAUDRATE     (115200)
#define EXAMPLE_STOP_BITS    (0)
#define EXAMPLE_PARITY       (0)
#define EXAMPLE_DATA_BITS    (8)

#define UART_NUM_BRIDGE      UART_NUM_1
#define RX_BUF_SIZE          (1024)
#define UART_TXD_PIN         (GPIO_NUM_17)
#define UART_RXD_PIN         (GPIO_NUM_18)
#define UART_BAUD_RATE       (115200)

#define USB_LIB_TASK_STACK_SIZE (4096)
#define UART_TX_TASK_STACK_SIZE (4096)

#define USB_RX_QUEUE_LENGTH  (10)
#define USB_RX_PACKET_MAX_SIZE (512)

// --- Global Variables and Type Definitions ---
namespace { // Anonymous namespace for internal linkage
static const char *TAG = "Host_VCP";
static SemaphoreHandle_t device_disconnected_sem;
static QueueHandle_t usb_rx_queue;

typedef struct {
    uint8_t *data;
    size_t len;
} usb_data_packet_t;

static bool handle_rx(const uint8_t *data, size_t data_len, void *arg)
{
    printf("USB RX [%d]: %.*s\n", data_len, (int)data_len, (const char*)data); // [修改] 修正: printf 格式字符串类型不匹配问题

    if (data_len == 0) {
        return true;
    }

    uint8_t *packet_data = (uint8_t *)malloc(data_len);
    if (packet_data == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for USB RX data! Data dropped.");
        return false;
    }

    memcpy(packet_data, data, data_len);

    usb_data_packet_t packet = {
        .data = packet_data,
        .len = data_len
    };

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (xQueueSendFromISR(usb_rx_queue, &packet, &xHigherPriorityTaskWoken) != pdPASS) {
        ESP_LOGE(TAG, "Failed to send USB RX data to queue! Queue full, data dropped.");
        free(packet_data);
    }

    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }

    return true;
}

static void handle_event(const cdc_acm_host_dev_event_data_t *event, void *user_ctx)
{
    switch (event->type) {
    case CDC_ACM_HOST_ERROR:
        ESP_LOGE(TAG, "CDC-ACM error has occurred, err_no = %d", event->data.error);
        break;
    case CDC_ACM_HOST_DEVICE_DISCONNECTED:
        ESP_LOGI(TAG, "Device suddenly disconnected");
        xSemaphoreGive(device_disconnected_sem);
        break;
    case CDC_ACM_HOST_SERIAL_STATE:
        ESP_LOGI(TAG, "Serial state notif 0x%04X", event->data.serial_state.val);
        break;
    case CDC_ACM_HOST_NETWORK_CONNECTION:
    default:
        break;
    }
}

static void usb_lib_task(void *arg)
{
    while (1) {
        uint32_t event_flags;
        usb_host_lib_handle_events(portMAX_DELAY, &event_flags);

        if (event_flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
            ESP_LOGI(TAG, "USB Host: No clients attached, freeing all devices.");
            ESP_ERROR_CHECK(usb_host_device_free_all());
        }
        if (event_flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) {
            ESP_LOGI(TAG, "USB Host: All devices freed.");
        }
    }
}
} // End of anonymous namespace

// --- UART Functions for Bridging ---

void uart_bridge_init(void)
{
    // [修改] 修正: 使用聚合初始化 {0} 后再配置，避免顺序问题和缺失成员警告
    uart_config_t uart_config = {0}; // Initialize all members to zero/false/NULL
    uart_config.baud_rate = UART_BAUD_RATE;
    uart_config.data_bits = UART_DATA_8_BITS;
    uart_config.parity = UART_PARITY_DISABLE;
    uart_config.stop_bits = UART_STOP_BITS_1;
    uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    // .rx_flow_ctrl_thresh and .flags are now implicitly set to 0 by {0} initializer.
    // If you need specific non-zero values, set them here explicitly.
    uart_config.source_clk = UART_SCLK_DEFAULT;


    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_BRIDGE, RX_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_BRIDGE, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_BRIDGE, UART_TXD_PIN, UART_RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(TAG, "UART%d initialized on TXD:%d, RXD:%d at %d baud", UART_NUM_BRIDGE, UART_TXD_PIN, UART_RXD_PIN, UART_BAUD_RATE);
}

int sendDataToUart(const char* logName, const uint8_t* data, size_t len)
{
    const int txBytes = uart_write_bytes(UART_NUM_BRIDGE, (const char*)data, len);
    if (txBytes < 0) {
        ESP_LOGE(logName, "Failed to write data to UART%d", UART_NUM_BRIDGE);
    } else {
        ESP_LOGI(logName, "Wrote %d bytes to UART%d", txBytes, UART_NUM_BRIDGE);
    }
    return txBytes;
}

static void uart_tx_task(void *arg)
{
    static const char *TX_TASK_TAG = "UART_TX_TASK";
    esp_log_level_set(TX_TASK_TAG, ESP_LOG_INFO);
    usb_data_packet_t rx_packet;

    while (1) {
        if (xQueueReceive(usb_rx_queue, &rx_packet, portMAX_DELAY) == pdPASS) {
            sendDataToUart(TX_TASK_TAG, rx_packet.data, rx_packet.len);
            free(rx_packet.data);
        } else {
            ESP_LOGE(TX_TASK_TAG, "Failed to receive data from USB RX queue (unexpected).");
        }
    }
}

extern "C" void app_main(void)
{
    uart_bridge_init();

    device_disconnected_sem = xSemaphoreCreateBinary();
    assert(device_disconnected_sem && "Failed to create device_disconnected_sem");

    usb_rx_queue = xQueueCreate(USB_RX_QUEUE_LENGTH, sizeof(usb_data_packet_t));
    assert(usb_rx_queue && "Failed to create usb_rx_queue");

    ESP_LOGI(TAG, "Installing USB Host driver.");
    // [修改] 修正: 使用聚合初始化 {0} 后再配置，避免顺序问题和缺失成员警告
    usb_host_config_t host_config = {0}; // Initialize all members to zero/false/NULL
    host_config.skip_phy_setup = false;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;
    // .root_port_unpowered and .enum_filter_cb are now implicitly set to 0/NULL by {0} initializer.

    ESP_ERROR_CHECK(usb_host_install(&host_config));

    BaseType_t task_created = xTaskCreate(usb_lib_task, "usb_lib", USB_LIB_TASK_STACK_SIZE, NULL, 10, NULL);
    assert(task_created == pdTRUE && "Failed to create usb_lib_task");

    task_created = xTaskCreate(uart_tx_task, "uart_tx_task", UART_TX_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 2, NULL);
    assert(task_created == pdTRUE && "Failed to create uart_tx_task");

    ESP_LOGI(TAG, "Installing CDC-ACM driver.");
    ESP_ERROR_CHECK(cdc_acm_host_install(NULL));

    VCP::register_driver<FT23x>();
    VCP::register_driver<CP210x>();
    VCP::register_driver<CH34x>();
    ESP_LOGI(TAG, "VCP drivers (FT23x, CP210x, CH34x) registered.");

    while (true) {
        const cdc_acm_host_device_config_t dev_config = {
            .connection_timeout_ms = 5000,
            .out_buffer_size = 512,
            .in_buffer_size = USB_RX_PACKET_MAX_SIZE,
            .event_cb = handle_event,
            .data_cb = handle_rx,
            .user_arg = NULL,
        };

        ESP_LOGI(TAG, "Attempting to open any VCP device... (waiting for %d ms)", (int)dev_config.connection_timeout_ms);
        auto vcp = std::unique_ptr<CdcAcmDevice>(VCP::open(&dev_config));

        if (vcp == nullptr) {
            ESP_LOGI(TAG, "Failed to open VCP device. Retrying in 1 second...");
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        vTaskDelay(pdMS_TO_TICKS(10));

        ESP_LOGI(TAG, "VCP device opened successfully. Setting up line coding.");
        cdc_acm_line_coding_t line_coding = {
            .dwDTERate = EXAMPLE_BAUDRATE,
            .bCharFormat = EXAMPLE_STOP_BITS,
            .bParityType = EXAMPLE_PARITY,
            .bDataBits = EXAMPLE_DATA_BITS,
        };
        ESP_ERROR_CHECK(vcp->line_coding_set(&line_coding));

        ESP_LOGI(TAG, "Sending initial data through CdcAcmDevice to USB.");
        uint8_t data_to_usb[] = "Hello from ESP32 USB Host!\n";
        ESP_ERROR_CHECK(vcp->tx_blocking(data_to_usb, sizeof(data_to_usb) - 1));
        ESP_ERROR_CHECK(vcp->set_control_line_state(true, true));

        ESP_LOGI(TAG, "VCP device is active. Waiting for disconnection or error...");
        xSemaphoreTake(device_disconnected_sem, portMAX_DELAY);
        ESP_LOGI(TAG, "VCP device disconnected. Restarting connection process.");
    }
}





