#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <memory>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi_types.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_log.h"
#include "cJSON.h"

#include "usb/cdc_acm_host.h"
#include "usb/vcp_ch34x.hpp"
#include "usb/vcp_cp210x.hpp"
#include "usb/vcp_ftdi.hpp"
#include "usb/vcp.hpp"
#include "usb/usb_host.h"
#include "nvs_flash.h"
#include "nvs.h"
#define NVS_NAMESPACE "config"
#define NVS_KEY_BEEP "beep_en"
using namespace esp_usb;

// --- Common TAG ---
static const char *TAG = "DRONE_DETECTOR";

// --- UART Configuration ---
// UART2 for receiving from detection board
#define UART2_NUM UART_NUM_2
#define UART2_TX_PIN (GPIO_NUM_15)
#define UART2_RX_PIN (GPIO_NUM_16)

// UART1 for forwarding processed data
#define FORWARD_UART_NUM UART_NUM_1
#define FORWARD_UART_TX_PIN (GPIO_NUM_17)
#define FORWARD_UART_RX_PIN (GPIO_NUM_18)

#define UART_BAUD_RATE 115200
#define UART1_BAUD_RATE 9600
#define UART_BUF_SIZE (1024)
#define LINE_BUF_SIZE (128)

// --- USB Configuration ---
#define USB_LIB_TASK_STACK_SIZE (4096)
#define USB_RX_QUEUE_LENGTH (10)
#define USB_RX_PACKET_MAX_SIZE (512)

// USB VCP Configuration
#define USB_BAUDRATE (115200)
#define USB_STOP_BITS (0)
#define USB_PARITY (0)
#define USB_DATA_BITS (8)

// --- Buzzer Configuration ---
#define BUZZER_GPIO GPIO_NUM_4
// 蜂鸣器
#define BUZZER_ON_DURATION_MS pdMS_TO_TICKS(200)  // 鸣叫时长 (200毫秒)
#define BUZZER_OFF_DURATION_MS pdMS_TO_TICKS(800) // 间隔时长 (800毫秒)

// --- Global Flag for Drone Detection ---
// 用于指示是否检测到无人机信号的全局标志
static volatile bool drone_detected_flag = false;
// 用于记录最后一次检测到无人机信号的时间
static TickType_t last_drone_detection_tick = 0;

// --- AT Command Control Variables ---
static volatile bool beep_enabled = true;
static QueueHandle_t uart1_at_queue; // UART1 AT指令接收队列

// --- USB Global Variables ---
static SemaphoreHandle_t device_disconnected_sem;
static QueueHandle_t usb_rx_queue;

typedef struct
{
    uint8_t *data;
    size_t len;
} usb_data_packet_t;

// --- DJI Model Identification based on Serial Number ---
typedef struct
{
    const char *prefix;
    const char *model_name;
} dji_prefix_to_model_t;

// --- WiFi Sniffer Configuration ---
static QueueHandle_t pkt_queue;

#define MAX_PKT_SIZE 512

// DJI Vendor IE Identifier
#define DJI_OUI_0 0xFA
#define DJI_OUI_1 0x0B
#define DJI_OUI_2 0xBC
#define DJI_VENDOR_TYPE 0x0D

typedef struct
{
    uint16_t len;
    wifi_pkt_rx_ctrl_t rx_ctrl;
    uint8_t payload[MAX_PKT_SIZE];
} pkt_item_t;

static const dji_prefix_to_model_t dji_prefix_map[] = {
    {"1Z", "Matrice 300 RTK"},
    {"3H", "Matrice 300 RTK"},
    {"M6", "Matrice 600 系列"},
    {"M8", "Matrice 600 系列"},
    {"05", "AGRAS MG-1 系列"},
    {"08", "AGRAS MG-1 系列"},
    {"0C", "AGRAS MG-1 系列"},
    {"0D", "AGRAS MG-1 系列"},
    {"0Y", "AGRAS MG-1 系列"},
    {"DA", "AGRAS MG-1 系列"},
    {"DI", "AGRAS MG-1 系列"},
    {"12", "AGRAS MG-1 系列"},
    {"14", "AGRAS MG-1 系列"},
    {"17", "AGRAS MG-1 系列"},
    {"45", "AGRAS T10"},
    {"3T", "AGRAS T10"},
    {"3U", "AGRAS T10"},
    {"4V", "AGRAS T10"},
    {"15", "Avata"},
    {"37", "FPV／Goggles"},
    {"0D", "FPV／Goggles"},
    {"0F", "FPV／Goggles"},
    {"FH", "Inspire 1 系列"},
    {"W1", "Inspire 1 系列"},
    {"W2", "Inspire 1 系列"},
    {"03", "Inspire 1 系列"},
    {"04", "Inspire 1 系列"},
    {"EB", "Inspire 2"},
    {"EH", "Inspire 2"},
    {"FA", "Inspire 2"},
    {"FB", "Inspire 2"},
    {"FC", "Inspire 2"},
    {"HI", "Inspire 2"},
    {"IA", "Inspire 2"},
    {"09", "Inspire 2"},
    {"0A", "Inspire 2"},
    {"0D", "Inspire 2"},
    {"15", "Inspire 3"},
    {"DK", "Matrice 100"},
    {"ED", "Matrice 100"},
    {"EK", "Matrice 100"},
    {"FJ", "Matrice 100"},
    {"M0", "Matrice 100"},
    {"P0", "Matrice 100"},
    {"04", "Matrice 100"},
    {"1D", "Matrice 200/210 系列"},
    {"1G", "Matrice 200/210 系列"},
    {"FI", "Matrice 200/210 系列"},
    {"GF", "Matrice 200/210 系列"},
    {"09", "Matrice 200/210 系列"},
    {"0F", "Matrice 200/210 系列"},
    {"0G", "Matrice 200/210 系列"},
    {"0N", "Matrice 200/210 系列"},
    {"17", "Matrice 200/210 系列"},
    {"15", "Matrice 30"},
    {"0K", "Mavic 2 系列"},
    {"0M", "Mavic 2 系列"},
    {"0P", "Mavic 2 系列"},
    {"12", "Mavic 2 系列"},
    {"13", "Mavic 2 系列"},
    {"16", "Mavic 2 系列"},
    {"1A", "Mavic 2 系列"},
    {"27", "Mavic 2 系列"},
    {"29", "Mavic 2 系列"},
    {"4G", "Mavic 2 系列"},
    {"FJ", "Mavic 2 系列"},
    {"FK", "Mavic 2 系列"},
    {"GD", "Mavic 2 系列"},
    {"IA", "Mavic 2 系列"},
    {"ID", "Mavic 2 系列"},
    {"SM", "Mavic 2 系列"},
    {"YC", "Mavic 2 系列"},
    {"15", "Mavic 3/3 Cine/3E/3T"},
    {"45", "Mavic 3/3 Cine/3E/3T"},
    {"4E", "Mavic 3/3 Cine/3E/3T"},
    {"56", "Mavic 3/3 Cine/3E/3T"},
    {"0K", "Mavic Air 系列"},
    {"15", "Mavic Air 系列"},
    {"1W", "Mavic Air 系列"},
    {"3N", "Mavic Air 系列"},
    {"3Y", "Mavic Air 系列"},
    {"1S", "Mavic Mini/ Mini 2 系列"},
    {"1T", "Mavic Mini/ Mini 2 系列"},
    {"1U", "Mavic Mini/ Mini 2 系列"},
    {"1W", "Mavic Mini/ Mini 2 系列"},
    {"37", "Mavic Mini/ Mini 2 系列"},
    {"39", "Mavic Mini/ Mini 2 系列"},
    {"48", "Mavic Mini/ Mini 2 系列"},
    {"3N", "Mavic Mini/ Mini 2 系列"},
    {"3Q", "Mavic Mini/ Mini 2 系列"},
    {"5D", "Mavic Mini/ Mini 2 系列"},
    {"5F", "Mavic Mini/ Mini 2 系列"},
    {"HH", "Mavic Mini/ Mini 2 系列"},
    {"HI", "Mavic Mini/ Mini 2 系列"},
    {"HK", "Mavic Mini/ Mini 2 系列"},
    {"JF", "Mavic Mini/ Mini 2 系列"},
    {"JH", "Mavic Mini/ Mini 2 系列"},
    {"YC", "Mavic Mini/ Mini 2 系列"},
    {"08", "Mavic Pro/Pro Platinum"},
    {"09", "Mavic Pro/Pro Platinum"},
    {"1S", "Mini SE"},
    {"1T", "Mini SE"},
    {"3Q", "Mini SE"},
    {"3T", "Mini SE"},
    {"4A", "Mini SE"},
    {"4C", "Mini SE"},
    {"4D", "Mini SE"},
    {"4G", "Mini SE"},
    {"YC", "Mini SE"},
    {"6C", "Mini 2 SE"},
    {"07", "Phantom 2"},
    {"0J", "Phantom 3 全系列"},
    {"GA", "Phantom 3 全系列"},
    {"GB", "Phantom 3 全系列"},
    {"HG", "Phantom 3 全系列"},
    {"P5", "Phantom 3 全系列"},
    {"P7", "Phantom 3 全系列"},
    {"03", "Phantom 3 全系列"},
    {"06", "Phantom 3 全系列"},
    {"07", "Phantom 3 全系列"},
    {"08", "Phantom 3 全系列"},
    {"0U", "Phantom 4 全系列"},
    {"0V", "Phantom 4 全系列"},
    {"0Y", "Phantom 4 全系列"},
    {"0Z", "Phantom 4 全系列"},
    {"11", "Phantom 4 全系列"},
    {"18", "Phantom 4 全系列"},
    {"1U", "Phantom 4 全系列"},
    {"37", "Phantom 4 全系列"},
    {"04", "Phantom 4 全系列"},
    {"07", "Phantom 4 全系列"},
    {"08", "Phantom 4 全系列"},
    {"0A", "Phantom 4 全系列"},
    {"0B", "Phantom 4 全系列"},
    {"0D", "Phantom 4 全系列"},
    {"0H", "Phantom 4 全系列"},
    {"0A", "Spark"},
    {"0B", "Spark"},
    {"0C", "Spark"},
    {"0T", "Tello"},
    {"0Q", "Wind 系列"},
    {"20", "Wind 系列"},
    {"06", "Wind 系列"},
    {"895", "DJI Air 3S"},
};

/**
 * @brief 根据序列号识别大疆无人机型号
 * * @param sn_in 输入的原始序列号 (UAS ID)
 * @return const char* 返回识别出的机型系列名称，如果无法识别则返回 "未知机型"
 */
const char *identify_dji_model(const char *sn_in)
{
    if (sn_in == NULL || strlen(sn_in) == 0)
    {
        return "未知机型";
    }

    // 创建一个可修改的、大写的序列号副本以进行处理
    char sn_work[40] = {0};
    strncpy(sn_work, sn_in, sizeof(sn_work) - 1);

    // 转换为大写
    for (int i = 0; sn_work[i]; i++)
    {
        sn_work[i] = toupper((unsigned char)sn_work[i]);
    }

    char *core = sn_work;

    // 1. 处理 "1581F" Remote ID 前缀
    if (strncmp(core, "1581F", 5) == 0)
    {
        core = core + 5;
        // 如果存在，移除结尾的 '0'
        int core_len = strlen(core);
        if (core_len > 0 && core[core_len - 1] == '0')
        {
            core[core_len - 1] = '\0';
        }
    }

    // 2. 遍历映射表，查找匹配的前缀
    int map_size = sizeof(dji_prefix_map) / sizeof(dji_prefix_to_model_t);
    for (int i = 0; i < map_size; i++)
    {
        const char *pfx = dji_prefix_map[i].prefix;
        if (strncmp(core, pfx, strlen(pfx)) == 0)
        {
            return dji_prefix_map[i].model_name; // 匹配
        }
    }

    return "未知机型";
}

// --- Drone Detection Board Data Parsing ---
typedef struct
{
    uint8_t type_code;
    const char *description;
} drone_type_map_t;

drone_type_map_t drone_type_mappings[] = {
    {0x01, "DJI LB Copter (P3A/P, P4/A/P, Inspire 1/2, M200)"},
    {0x02, "DJI OCU Copter (Mavic/Pro, P4P V2, M2/Pro, Air2, Mini3, M30)"},
    {0x03, "DJI Special (P4RTK)"},
    {0x04, "DJI Special (MINI2)"},
    {0x05, "DJI O3+ Copter (Mavic 3, AVATA)"},
    {0x06, "DJI O3 Copter (FPV, Air2S, Mini3Pro)"},
    {0x07, "DJI O4 Copter"},
    {0x10, "SkyLink (AUTEL EVO2)"},
    {0x11, "SkyLink (AUTEL LITE/NANO)"},
    {0x12, "SkyLink (AUTEL EVO2 PRO)"},
    {0x20, "FM Analog Video (DIY FPV)"},
    {0x30, "WiFi Copter (P3S, SPARK, TELLO, PARROT)"},
    {0x00, "Unidentified"}};

typedef struct
{
    const char *type_id;
    const char *brand;
    const char *protocol;
    const char *models;
} drone_type_info_t;

static const drone_type_info_t drone_types[] = {
    {"20", "FPV", "FM", "FPV自组"},
    {"01", "DJI", "DJI Lightbridge 2", "DJI P3A/P3P/Inspire1/Inspire2"},
    {"02", "DJI", "DJI OcuSync", "DJI P3A/P3P/P4/P4P/P4PV2.0/Mavic Pro/Mavic 2/Air2/Mini3/"},
    {"03", "DJI", "DJI P4 RTK", ""},
    {"04", "DJI", "DJI O2", "DJI Mini 2/2SE"},
    {"05", "DJI", "DJI O3+", "MAVIC 3 /Mavic 3Pro/Mavic 3 Classic/DJI AVATA"},
    {"06", "DJI", "DJI O3", "DJI FPV/Mini3 Pro/Air 2S/Mini 3Pro"},
    {"07", "DJI", "DJI O4", "DJI Air 3/Mini 4Pro"},
    {"10", "AUTEL", "AUTEL EVO2", ""},
    {"11", "AUTEL", "AUTEL EVO LITE/NANO", "LITE+/NANO+"},
    {"12", "AUTEL", "AUTEL EVO2 PRO", "PRO/PRO V2 /PRO V3"},
    {"99", "", "", ""}};

const char *get_drone_description(uint8_t type_code)
{
    for (size_t i = 0; i < sizeof(drone_type_mappings) / sizeof(drone_type_mappings[0]); ++i)
    {
        if (drone_type_mappings[i].type_code == type_code)
        {
            return drone_type_mappings[i].description;
        }
    }
    return "Unknown Type";
}

bool load_beep_status(void)
{
    nvs_handle_t handle;
    bool result = true; // 默认启用

    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) == ESP_OK)
    {
        uint8_t stored_value = 1;
        size_t required_size = sizeof(stored_value);

        if (nvs_get_u8(handle, NVS_KEY_BEEP, &stored_value) == ESP_OK)
        {
            result = (stored_value == 1);
            ESP_LOGI(TAG, "Loaded beep status from NVS: %s", result ? "ENABLED" : "DISABLED");
        }
        else
        {
            ESP_LOGI(TAG, "No saved beep status, using default: ENABLED");
        }
        nvs_close(handle);
    }
    return result;
}

/**
 * @brief 保存蜂鸣器状态到NVS
 */
void save_beep_status(bool enabled)
{
    nvs_handle_t handle;

    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK)
    {
        uint8_t value = enabled ? 1 : 0;
        if (nvs_set_u8(handle, NVS_KEY_BEEP, value) == ESP_OK)
        {
            nvs_commit(handle);
            ESP_LOGI(TAG, "Saved beep status to NVS: %s", enabled ? "ENABLED" : "DISABLED");
        }
        nvs_close(handle);
    }
}

// --- Buzzer Control Functions ---
void buzzer_init(void)
{
    gpio_reset_pin(BUZZER_GPIO);
    /* Set the GPIO as a push/pull output mode */
    gpio_set_direction(BUZZER_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_GPIO, 0); // 初始状态确保蜂鸣器关闭
    ESP_LOGI(TAG, "Buzzer GPIO%d initialized.", BUZZER_GPIO);
}

void buzzer_on(void)
{
    gpio_set_level(BUZZER_GPIO, 1);
}

// 关闭蜂鸣器
void buzzer_off(void)
{
    gpio_set_level(BUZZER_GPIO, 0);
}

// --- USB Host Functions ---
namespace
{ // Anonymous namespace for internal linkage

    static bool handle_rx(const uint8_t *data, size_t data_len, void *arg)
    {
        printf("USB RX [%zu]: %.*s\n", data_len, (int)data_len, (const char *)data);

        if (data_len == 0)
        {
            return true;
        }

        uint8_t *packet_data = (uint8_t *)malloc(data_len);
        if (packet_data == NULL)
        {
            ESP_LOGE(TAG, "Failed to allocate memory for USB RX data! Data dropped.");
            return false;
        }

        memcpy(packet_data, data, data_len);

        usb_data_packet_t packet = {
            .data = packet_data,
            .len = data_len};

        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if (xQueueSendFromISR(usb_rx_queue, &packet, &xHigherPriorityTaskWoken) != pdPASS)
        {
            ESP_LOGE(TAG, "Failed to send USB RX data to queue! Queue full, data dropped.");
            free(packet_data);
        }

        if (xHigherPriorityTaskWoken == pdTRUE)
        {
            // portYIELD_FROM_ISR();
            portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
        }

        return true;
    }

    static void handle_event(const cdc_acm_host_dev_event_data_t *event, void *user_ctx)
    {
        switch (event->type)
        {
        case CDC_ACM_HOST_ERROR:
            ESP_LOGE(TAG, "CDC-ACM error has occurred, err_no = %d", event->data.error);
            break;
        case CDC_ACM_HOST_DEVICE_DISCONNECTED:
            ESP_LOGI(TAG, "USB Device suddenly disconnected");
            xSemaphoreGive(device_disconnected_sem);
            break;
        case CDC_ACM_HOST_SERIAL_STATE:
            ESP_LOGI(TAG, "USB Serial state notif 0x%04X", event->data.serial_state.val);
            break;
        case CDC_ACM_HOST_NETWORK_CONNECTION:
        default:
            break;
        }
    }

    static void usb_lib_task(void *arg)
    {
        while (1)
        {
            uint32_t event_flags;
            usb_host_lib_handle_events(portMAX_DELAY, &event_flags);

            if (event_flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS)
            {
                ESP_LOGI(TAG, "USB Host: No clients attached, freeing all devices.");
                ESP_ERROR_CHECK(usb_host_device_free_all());
            }
            if (event_flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE)
            {
                ESP_LOGI(TAG, "USB Host: All devices freed.");
            }
        }
    }

}

static const drone_type_info_t *find_drone_type(const char *type_str)
{
    for (int i = 0; drone_types[i].type_id[0] != '\0'; i++)
    {
        if (strcmp(drone_types[i].type_id, type_str) == 0)
        {
            return &drone_types[i];
        }
    }
    return NULL;
}

static void process_and_forward_usb_data(const uint8_t *data, size_t len)
{
    ESP_LOGD(TAG, "Raw USB data [%zu bytes]: %.*s", len, (int)len, (const char *)data);

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        ESP_LOGE(TAG, "Failed to create cJSON object for USB data.");
        return;
    }

    cJSON_AddStringToObject(root, "source", "USB_SERIAL");

    // 尝试解析特定格式的数据: F[xxxx]R[xxx]T=[str]#C[xxx][\r][\n]
    if (len >= 15 && data[0] == 'F' && data[5] == 'R' && data[9] == 'T' && data[10] == '=')
    {
        char line_buffer[len - 1];
        memcpy(line_buffer, data, len - 2);
        line_buffer[len - 2] = '\0';

        char freq_str[5] = {0};
        char rssi_str[4] = {0};
        char type_str[21] = {0};
        char checksum_str[4] = {0};

        int scan_count = sscanf(line_buffer, "F%4sR%3sT=%20[^#]#C%3s",
                                freq_str, rssi_str, type_str, checksum_str);

        if (scan_count == 4)
        {
            int freq = atoi(freq_str);
            int rssi = atoi(rssi_str);
            int received_checksum = atoi(checksum_str);

            // 计算校验和
            unsigned char calculated_checksum = 0;
            char *hash_pos = strchr(line_buffer, '#');
            if (hash_pos != NULL)
            {
                for (char *ptr = line_buffer; ptr < hash_pos; ptr++)
                {
                    calculated_checksum = (calculated_checksum + *ptr) % 256;
                }
            }

            bool checksum_valid = (calculated_checksum == received_checksum);

            cJSON_AddNumberToObject(root, "freq_mhz", freq);
            cJSON_AddNumberToObject(root, "rssi", rssi);
            cJSON_AddStringToObject(root, "type_desc", type_str);
            // cJSON_AddNumberToObject(root, "checksum_received", received_checksum);
            // cJSON_AddNumberToObject(root, "checksum_calculated", calculated_checksum);
            // cJSON_AddBoolToObject(root, "checksum_valid", checksum_valid);

            const drone_type_info_t *drone_info = find_drone_type(type_str);
            if (drone_info != NULL)
            {
                cJSON_AddStringToObject(root, "drone_brand", drone_info->brand);
                cJSON_AddStringToObject(root, "drone_protocol", drone_info->protocol);
                cJSON_AddStringToObject(root, "drone_models", drone_info->models);
                // cJSON_AddStringToObject(root, "detection_status", "IDENTIFIED");

                ESP_LOGI(TAG, "Drone identified: %s %s", drone_info->brand, drone_info->protocol);
            }
            else
            {
                cJSON_AddStringToObject(root, "drone_brand", "UNKNOWN");
                cJSON_AddStringToObject(root, "drone_protocol", "UNKNOWN");
                cJSON_AddStringToObject(root, "drone_models", "");
                cJSON_AddStringToObject(root, "detection_status", "UNIDENTIFIED");

                ESP_LOGW(TAG, "Unknown drone type: %s", type_str);
            }

            if (freq > 0 || rssi != 0 || strlen(type_str) > 0)
            {
                drone_detected_flag = true;
                last_drone_detection_tick = xTaskGetTickCount();
                ESP_LOGI(TAG, "Drone detected via USB Serial! Setting flag.");
            }
        }
        else
        {
            ESP_LOGW(TAG, "USB data did not match expected format: %.*s", (int)len - 2, (const char *)data);

            char *raw_data_str = (char *)malloc(len + 1);
            if (raw_data_str != NULL)
            {
                memcpy(raw_data_str, data, len);
                raw_data_str[len] = '\0';
                cJSON_AddStringToObject(root, "raw_usb_data", raw_data_str);
                cJSON_AddStringToObject(root, "detection_status", "PARSE_ERROR");
                free(raw_data_str);
            }
        }
    }
    else
    {
        cJSON_Delete(root);
        return;
    }

    char *json_string = cJSON_PrintUnformatted(root);
    if (json_string == NULL)
    {
        ESP_LOGE(TAG, "Failed to print cJSON object for USB data.");
        cJSON_Delete(root);
        return;
    }

    ESP_LOGI(TAG, "Processed USB Data (JSON): %s", json_string);
    uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
    uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2);
    // 清理内存
    cJSON_Delete(root);
    free(json_string);
}
// --- USB data processing task ---
static void usb_rx_task(void *arg)
{
    static const char *USB_RX_TAG = "USB_RX_TASK";
    usb_data_packet_t rx_packet;

    while (1)
    {
        if (xQueueReceive(usb_rx_queue, &rx_packet, portMAX_DELAY) == pdPASS)
        {
            process_and_forward_usb_data(rx_packet.data, rx_packet.len);
            free(rx_packet.data);
        }
        else
        {
            ESP_LOGE(USB_RX_TAG, "Failed to receive data from USB RX queue (unexpected).");
        }
    }
}

// --- USB connection management task ---
static void usb_connection_task(void *arg)
{
    while (true)
    {
        const cdc_acm_host_device_config_t dev_config = {
            .connection_timeout_ms = 5000,
            .out_buffer_size = 512,
            .in_buffer_size = USB_RX_PACKET_MAX_SIZE,
            .event_cb = handle_event,
            .data_cb = handle_rx,
            .user_arg = NULL,
        };

        ESP_LOGI(TAG, "Attempting to open any USB VCP device... (waiting for %d ms)", (int)dev_config.connection_timeout_ms);
        auto vcp = std::unique_ptr<CdcAcmDevice>(VCP::open(&dev_config));

        if (vcp == nullptr)
        {
            ESP_LOGI(TAG, "Failed to open USB VCP device. Retrying in 1 second...");
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        vTaskDelay(pdMS_TO_TICKS(10));

        ESP_LOGI(TAG, "USB VCP device opened successfully. Setting up line coding.");
        cdc_acm_line_coding_t line_coding = {
            .dwDTERate = USB_BAUDRATE,
            .bCharFormat = USB_STOP_BITS,
            .bParityType = USB_PARITY,
            .bDataBits = USB_DATA_BITS,
        };
        ESP_ERROR_CHECK(vcp->line_coding_set(&line_coding));

        ESP_LOGI(TAG, "Sending initial data through USB CdcAcmDevice.");
        uint8_t data_to_usb[] = "Hello from ESP32 Drone Detector!\n";
        ESP_ERROR_CHECK(vcp->tx_blocking(data_to_usb, sizeof(data_to_usb) - 1));
        ESP_ERROR_CHECK(vcp->set_control_line_state(true, true));

        ESP_LOGI(TAG, "USB VCP device is active. Waiting for disconnection or error...");
        xSemaphoreTake(device_disconnected_sem, portMAX_DELAY);
        ESP_LOGI(TAG, "USB VCP device disconnected. Restarting connection process.");
    }
}

// --- UART2 Data Processing and Forwarding ---
static QueueHandle_t uart2_queue;
static char uart2_line_buffer[LINE_BUF_SIZE];
static int uart2_line_buffer_idx = 0;

static void process_and_forward_uart_data(const char *data_line)
{
    ESP_LOGD(TAG, "Raw data from UART2: [%s]", data_line);

    if (strlen(data_line) < 15 || data_line[0] != 'F' || data_line[5] != 'R' || data_line[9] != 'T' || data_line[12] != 'C')
    {
        ESP_LOGW(TAG, "Invalid UART2 data format: %s", data_line);
        return;
    }

    char freq_str[5] = {0};
    char rssi_str[4] = {0};
    char type_str[3] = {0};
    char c_val_str[4] = {0};

    strncpy(freq_str, data_line + 1, 4);
    strncpy(rssi_str, data_line + 6, 3);
    strncpy(type_str, data_line + 10, 2);
    strncpy(c_val_str, data_line + 13, 3);

    int freq = atoi(freq_str);
    int rssi = atoi(rssi_str);
    uint8_t type_code = (uint8_t)strtol(type_str, NULL, 16);

    const char *type_desc = get_drone_description(type_code);

    // 构建 JSON 对象
    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        ESP_LOGE(TAG, "Failed to create cJSON object for UART data.");
        return;
    }

    cJSON_AddStringToObject(root, "source", "UART_DRONE");
    cJSON_AddNumberToObject(root, "freq_mhz", freq);
    cJSON_AddNumberToObject(root, "rssi", rssi);
    cJSON_AddStringToObject(root, "type_hex", type_str); // Preserve original hex string
    cJSON_AddStringToObject(root, "type_desc", type_desc);
    cJSON_AddStringToObject(root, "raw_c", c_val_str);

    char *json_string = cJSON_PrintUnformatted(root); // 生成紧凑的 JSON 字符串
    if (json_string == NULL)
    {
        ESP_LOGE(TAG, "Failed to print cJSON object for UART data.");
        cJSON_Delete(root);
        return;
    }

    ESP_LOGI(TAG, "Processed UART Data (JSON): %s", json_string);
    uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
    uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // 添加换行符

    // 如果通过UART检测到无人机信号，设置标志并更新时间
    if (freq > 0 || rssi != 0 || type_code != 0x00)
    { // 假设任何非默认值表示检测到
        drone_detected_flag = true;
        last_drone_detection_tick = xTaskGetTickCount();
        ESP_LOGI(TAG, "Drone detected via UART! Setting flag.");
    }

    cJSON_Delete(root); // 释放 cJSON 对象及其所有子项
    free(json_string);  // 释放 cJSON_PrintUnformatted 分配的内存
}

static void uart2_rx_task(void *arg)
{
    uart_event_t event;
    uint8_t *data_tmp = (uint8_t *)malloc(UART_BUF_SIZE);
    if (data_tmp == NULL)
    {
        ESP_LOGE(TAG, "Failed to allocate memory for UART data buffer");
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "UART2 RX task started.");
    for (;;)
    {
        if (xQueueReceive(uart2_queue, (void *)&event, (TickType_t)portMAX_DELAY))
        {
            switch (event.type)
            {
            case UART_DATA:
            {
                int len = uart_read_bytes(UART2_NUM, data_tmp, event.size, portMAX_DELAY);
                if (len > 0)
                {
                    for (int i = 0; i < len; i++)
                    {
                        if (data_tmp[i] == '\n' && uart2_line_buffer_idx > 0 && uart2_line_buffer[uart2_line_buffer_idx - 1] == '\r')
                        {
                            uart2_line_buffer[uart2_line_buffer_idx - 1] = '\0';
                            process_and_forward_uart_data(uart2_line_buffer);
                            uart2_line_buffer_idx = 0;
                        }
                        else if (uart2_line_buffer_idx < LINE_BUF_SIZE - 1)
                        {
                            uart2_line_buffer[uart2_line_buffer_idx++] = data_tmp[i];
                        }
                        else
                        {
                            ESP_LOGW(TAG, "Line buffer overflow, discarding line from UART2.");
                            uart2_line_buffer_idx = 0;
                        }
                    }
                }
            }
            break;
            case UART_FIFO_OVF:
                ESP_LOGW(TAG, "UART2 HW FIFO overflow");
                uart_flush_input(UART2_NUM);
                xQueueReset(uart2_queue);
                uart2_line_buffer_idx = 0;
                break;
            case UART_BUFFER_FULL:
                ESP_LOGW(TAG, "UART2 Ring Buffer full");
                uart_flush_input(UART2_NUM);
                xQueueReset(uart2_queue);
                uart2_line_buffer_idx = 0;
                break;
            default:
                ESP_LOGW(TAG, "Unhandled UART2 event type: %d", event.type);
                uart2_line_buffer_idx = 0;
                break;
            }
        }
    }
    free(data_tmp);
    vTaskDelete(NULL);
}

// --- AT command ---
static void uart1_at_command_task(void *arg)
{
    static const char *AT_TAG = "AT_COMMAND";
    uart_event_t event;
    uint8_t *data_buffer = (uint8_t *)malloc(UART_BUF_SIZE);
    char line_buffer[128];
    int line_buffer_idx = 0;

    if (data_buffer == NULL)
    {
        ESP_LOGE(AT_TAG, "Failed to allocate memory for AT command buffer");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(AT_TAG, "AT command processing task started.");

    while (1)
    {
        if (xQueueReceive(uart1_at_queue, (void *)&event, portMAX_DELAY))
        {
            switch (event.type)
            {
            case UART_DATA:
            {
                int len = uart_read_bytes(FORWARD_UART_NUM, data_buffer, event.size, portMAX_DELAY);
                if (len > 0)
                {
                    for (int i = 0; i < len; i++)
                    {
                        char ch = (char)data_buffer[i];

                        if (ch == '\n' && line_buffer_idx > 0)
                        {
                            // 移除可能的\r
                            if (line_buffer[line_buffer_idx - 1] == '\r')
                            {
                                line_buffer[line_buffer_idx - 1] = '\0';
                            }
                            else
                            {
                                line_buffer[line_buffer_idx] = '\0';
                            }
                            char command[128];
                            strncpy(command, line_buffer, sizeof(command) - 1);
                            command[sizeof(command) - 1] = '\0';
                            ESP_LOGI(AT_TAG, "Received AT command: [%s]", line_buffer);
                            if (strncmp(command, "AT+BEEP=1", 9) == 0)
                            {
                                beep_enabled = true;
                                save_beep_status(true);
                                ESP_LOGI(AT_TAG, "Beep enabled - drone detection will trigger beeper");
                                uart_write_bytes(FORWARD_UART_NUM, "OK\r\n", 4);
                            }
                            else if (strncmp(command, "AT+BEEP=0", 9) == 0)
                            {
                                beep_enabled = false;
                                save_beep_status(false);
                                ESP_LOGI(AT_TAG, "Beep disabled - drone detection will NOT trigger beeper");
                                uart_write_bytes(FORWARD_UART_NUM, "OK\r\n", 4);
                            }
                            // if (strncmp(line_buffer, "AT+BEEP=1", 9) == 0) {
                            //     beep_enabled = true;
                            //     ESP_LOGI(AT_TAG, "Beep enabled - drone detection will trigger beeper");
                            //     uart_write_bytes(FORWARD_UART_NUM, "OK\r\n", 4);
                            // }
                            // else if (strncmp(line_buffer, "AT+BEEP=0", 9) == 0) {
                            //     beep_enabled = false;
                            //     ESP_LOGI(AT_TAG, "Beep disabled - drone detection will NOT trigger beeper");
                            //     uart_write_bytes(FORWARD_UART_NUM, "OK\r\n", 4);
                            // }
                            else if (strncmp(line_buffer, "AT+BEEP?", 8) == 0)
                            {
                                if (beep_enabled)
                                {
                                    uart_write_bytes(FORWARD_UART_NUM, "+BEEP:1\r\nOK\r\n", 12);
                                }
                                else
                                {
                                    uart_write_bytes(FORWARD_UART_NUM, "+BEEP:0\r\nOK\r\n", 12);
                                }
                            }
                            else if (strncmp(line_buffer, "AT", 2) == 0)
                            {
                                uart_write_bytes(FORWARD_UART_NUM, "OK\r\n", 4);
                            }
                            else
                            {
                                ESP_LOGW(AT_TAG, "Unknown AT command: %s", line_buffer);
                                uart_write_bytes(FORWARD_UART_NUM, "ERROR\r\n", 7);
                            }

                            line_buffer_idx = 0; // 重置行缓冲区
                        }
                        else if (ch != '\r' && ch != '\n' && line_buffer_idx < sizeof(line_buffer) - 1)
                        {
                            line_buffer[line_buffer_idx++] = ch;
                        }
                        else if (line_buffer_idx >= sizeof(line_buffer) - 1)
                        {
                            // 行缓冲区溢出，重置
                            ESP_LOGW(AT_TAG, "AT command line buffer overflow, resetting");
                            line_buffer_idx = 0;
                        }
                    }
                }
                break;
            }
            case UART_FIFO_OVF:
                ESP_LOGW(AT_TAG, "UART1 HW FIFO overflow");
                uart_flush_input(FORWARD_UART_NUM);
                xQueueReset(uart1_at_queue);
                line_buffer_idx = 0;
                break;
            case UART_BUFFER_FULL:
                ESP_LOGW(AT_TAG, "UART1 Ring Buffer full");
                uart_flush_input(FORWARD_UART_NUM);
                xQueueReset(uart1_at_queue);
                line_buffer_idx = 0;
                break;
            default:
                ESP_LOGW(AT_TAG, "Unhandled UART1 event type: %d", event.type);
                line_buffer_idx = 0;
                break;
            }
        }
    }

    free(data_buffer);
    vTaskDelete(NULL);
}

// Promiscuous callback
static void sniffer_cb(void *buf, wifi_promiscuous_pkt_type_t type)
{
    if (type != WIFI_PKT_MGMT)
        return;

    const wifi_promiscuous_pkt_t *pkt = (const wifi_promiscuous_pkt_t *)buf;
    if (!pkt || pkt->rx_ctrl.sig_len > MAX_PKT_SIZE)
        return;

    pkt_item_t item;
    item.len = pkt->rx_ctrl.sig_len;
    item.rx_ctrl = pkt->rx_ctrl;
    memcpy(item.payload, pkt->payload, item.len);

    BaseType_t woke = pdFALSE;
    if (xQueueSendFromISR(pkt_queue, &item, &woke) != pdTRUE)
    {
        // If queue is full, make space by dropping the oldest item
        pkt_item_t dummy;
        xQueueReceiveFromISR(pkt_queue, &dummy, NULL);
        xQueueSendFromISR(pkt_queue, &item, &woke);
    }
    if (woke)
        portYIELD_FROM_ISR();
}

// Channel hopping task
static void channel_hop_task(void *pv)
{
    const int chs[] = {1, 6, 11};
    int idx = 0;
    while (1)
    {
        esp_wifi_set_channel(chs[idx], WIFI_SECOND_CHAN_NONE);
        vTaskDelay(pdMS_TO_TICKS(400));
        idx = (idx + 1) % 3;
    }
}

// Parse Basic ID Block and add to JSON
// MODIFIED FUNCTION
static void parse_basic_id_and_add_json(cJSON *blocks_array, const uint8_t *data)
{
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;

    uint8_t id_ua_type = data[1];
    uint8_t id_type = (id_ua_type >> 4) & 0x0F;
    uint8_t ua_type = id_ua_type & 0x0F;

    char uas_id[21] = {0};
    memcpy(uas_id, data + 2, 20);
    // Trim trailing nulls/spaces if any (and other non-printable chars)
    for (int i = 19; i >= 0; i--)
    {
        if (uas_id[i] == 0 || uas_id[i] == ' ' || !isprint((unsigned char)uas_id[i]))
        {
            uas_id[i] = 0;
        }
        else
        {
            break;
        }
    }

    const char *id_type_str[] = {"None", "Serial Number", "CAA Registration ID", "UTM ID", "Specific Session ID", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
    const char *ua_type_str[] = {"None", "Aeroplane", "Multirotor", "Helicopter", "Gyroplane", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL)
        return;

    cJSON_AddStringToObject(block_obj, "block_type", "Basic ID");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddNumberToObject(block_obj, "id_type_code", id_type);
    cJSON_AddStringToObject(block_obj, "id_type_desc", id_type_str[id_type]);
    cJSON_AddNumberToObject(block_obj, "ua_type_code", ua_type);
    cJSON_AddStringToObject(block_obj, "ua_type_desc", ua_type_str[ua_type]);
    cJSON_AddStringToObject(block_obj, "uas_id", strlen(uas_id) > 0 ? uas_id : "");

    // --- NEW: DJI Model Identification Logic ---
    if (strlen(uas_id) > 0)
    {
        const char *model_name = identify_dji_model(uas_id);
        const char *brand_name = "未知品牌"; // Default brand

        // If the model was identified from our list, it's a DJI drone.
        // Also check for the "1581" prefix as a primary indicator for DJI Remote ID.
        if (strcmp(model_name, "未知机型") != 0 || strncmp(uas_id, "1581", 4) == 0)
        {
            brand_name = "大疆 (DJI)";
        }

        // Add drone brand and model to the JSON object
        cJSON_AddStringToObject(block_obj, "drone_brand", brand_name);
        cJSON_AddStringToObject(block_obj, "drone_model", model_name);
    }
    else
    {
        cJSON_AddStringToObject(block_obj, "drone_brand", "未知品牌");
        cJSON_AddStringToObject(block_obj, "drone_model", "未知机型");
    }
    // --- END of new logic ---

    cJSON_AddItemToArray(blocks_array, block_obj);
}

// Parse Location/Vector Block and add to JSON
static void parse_location_and_add_json(cJSON *blocks_array, const uint8_t *data)
{
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;

    uint8_t status_byte = data[1];
    uint8_t op_status = (status_byte >> 4) & 0x0F;
    bool height_type_agl = (status_byte & 0x04) != 0; // 0: HAE, 1: AGL
    bool speed_mult = (status_byte & 0x01) != 0;

    uint8_t direction = data[2];
    uint8_t ground_speed_raw = data[3];
    int8_t vertical_speed_raw = (int8_t)data[4];

    int32_t lat_raw = data[5] | (data[6] << 8) | (data[7] << 16) | (data[8] << 24);
    int32_t lon_raw = data[9] | (data[10] << 8) | (data[11] << 16) | (data[12] << 24);

    uint16_t pressure_alt_raw = data[13] | (data[14] << 8);
    uint16_t geodetic_alt_raw = data[15] | (data[16] << 8);
    uint16_t height_raw = data[17] | (data[18] << 8);

    uint16_t timestamp_raw = data[21] | (data[22] << 8);

    const char *op_status_str[] = {"Undeclared", "Ground", "Airborne", "Emergency"};

    float speed_factor = speed_mult ? 0.75f : 0.25f; // m/s
    float vert_speed_factor = 0.5f;                  // m/s
    float alt_factor = 0.5f;                         // m
    float coord_factor = 10000000.0;                 // degrees

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL)
        return;

    cJSON_AddStringToObject(block_obj, "block_type", "Location/Vector");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddStringToObject(block_obj, "op_status", op_status < 4 ? op_status_str[op_status] : "Unknown");
    cJSON_AddNumberToObject(block_obj, "direction_deg", direction);
    cJSON_AddNumberToObject(block_obj, "ground_speed_mps", ground_speed_raw * speed_factor);
    cJSON_AddNumberToObject(block_obj, "vertical_speed_mps", vertical_speed_raw * vert_speed_factor);
    cJSON_AddNumberToObject(block_obj, "latitude_deg", lat_raw / coord_factor);
    cJSON_AddNumberToObject(block_obj, "longitude_deg", lon_raw / coord_factor);
    cJSON_AddNumberToObject(block_obj, "pressure_altitude_m", (pressure_alt_raw * alt_factor) - 1000.0f);
    cJSON_AddNumberToObject(block_obj, "geodetic_altitude_m", (geodetic_alt_raw * alt_factor) - 1000.0f);
    cJSON_AddNumberToObject(block_obj, "height_m", (height_raw * alt_factor) - 1000.0f);
    cJSON_AddStringToObject(block_obj, "height_type", height_type_agl ? "AGL" : "HAE");
    cJSON_AddNumberToObject(block_obj, "timestamp_s", timestamp_raw * 0.1f);

    cJSON_AddItemToArray(blocks_array, block_obj);
}

// Parse System Block and add to JSON
static void parse_system_and_add_json(cJSON *blocks_array, const uint8_t *data)
{
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;

    uint8_t flags = data[1];
    uint8_t op_loc_type = flags & 0x03;

    int32_t op_lat_raw = data[2] | (data[3] << 8) | (data[4] << 16) | (data[5] << 24);
    int32_t op_lon_raw = data[6] | (data[7] << 8) | (data[8] << 16) | (data[9] << 24);

    uint16_t area_count = data[10] | (data[11] << 8);
    uint8_t area_radius = data[12];
    uint16_t area_ceiling_raw = data[13] | (data[14] << 8);
    uint16_t area_floor_raw = data[15] | (data[16] << 8);

    const char *op_loc_str[] = {"Take-Off", "Live GNSS", "Fixed", "Reserved"};
    float alt_factor = 0.5f;         // m
    float coord_factor = 10000000.0; // degrees

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL)
        return;

    cJSON_AddStringToObject(block_obj, "block_type", "System");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddStringToObject(block_obj, "op_location_type", op_loc_type < 4 ? op_loc_str[op_loc_type] : "Unknown");
    cJSON_AddNumberToObject(block_obj, "op_latitude_deg", op_lat_raw / coord_factor);
    cJSON_AddNumberToObject(block_obj, "op_longitude_deg", op_lon_raw / coord_factor);
    cJSON_AddNumberToObject(block_obj, "area_count", area_count);
    cJSON_AddNumberToObject(block_obj, "area_radius_m", area_radius * 10);
    cJSON_AddNumberToObject(block_obj, "area_ceiling_m", (area_ceiling_raw * alt_factor) - 1000.0f);
    cJSON_AddNumberToObject(block_obj, "area_floor_m", (area_floor_raw * alt_factor) - 1000.0f);

    cJSON_AddItemToArray(blocks_array, block_obj);
}

// Parse Unknown Block type and add to JSON
static void parse_unknown_block_and_add_json(cJSON *blocks_array, const uint8_t *data, uint8_t msg_type)
{
    char hex_str[76] = {0}; // 25 bytes * 3 chars/byte + 1 for null
    for (int i = 0; i < 25; i++)
    {
        sprintf(hex_str + i * 3, "%02X ", data[i]);
    }
    hex_str[75] = '\0'; // Ensure null termination

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL)
        return;

    cJSON_AddStringToObject(block_obj, "block_type", "Unknown");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddStringToObject(block_obj, "raw_data_hex", hex_str);

    cJSON_AddItemToArray(blocks_array, block_obj);
}

static void sniffer_task(void *pv)
{
    pkt_item_t item;
    uint32_t total_packets = 0;
    uint32_t valid_packets = 0;
    TickType_t stats_timer = xTaskGetTickCount();

    for (;;)
    {
        if (xQueueReceive(pkt_queue, &item, pdMS_TO_TICKS(100)) != pdTRUE)
        {
            continue;
        }

        total_packets++;
        const uint8_t *p = item.payload;
        int len = item.len;

        // Check for Beacon frame
        if (len < 36 || (p[0] & 0xFC) != 0x80)
        { // Frame Control, bits 2,3 = 00 (management frame)
            continue;
        }

        // Search for DJI Vendor IE (Element ID 0xDD)
        int pos = 36; // Start searching after fixed-length beacon frame components

        while (pos + 2 < len)
        {
            uint8_t eid = p[pos];      // Element ID
            uint8_t elen = p[pos + 1]; // Element Length

            if (pos + 2 + elen > len)
                break; // Ensure element data fits within packet

            if (eid == 0xDD && elen >= 7)
            {                                      // Vendor Specific IE (0xDD) and minimum length for OUI + Type
                const uint8_t *data = p + pos + 2; // Pointer to IE data (after EID and Length)

                // Check for DJI OUI and Vendor Type
                if (data[0] == DJI_OUI_0 && data[1] == DJI_OUI_1 &&
                    data[2] == DJI_OUI_2 && data[3] == DJI_VENDOR_TYPE)
                {

                    valid_packets++;
                    // 如果通过Wi-Fi sniffer检测到无人机信号，设置标志并更新时间
                    drone_detected_flag = true;
                    last_drone_detection_tick = xTaskGetTickCount();
                    ESP_LOGI(TAG, "Drone detected via Wi-Fi Sniffer! Setting flag.");

                    // Create root JSON object for this Wi-Fi detection
                    cJSON *root = cJSON_CreateObject();
                    if (root == NULL)
                    {
                        ESP_LOGE(TAG, "Failed to create cJSON root for Wi-Fi data.");
                        break; // Skip to next packet
                    }

                    cJSON_AddStringToObject(root, "source", "WIFI_DRONE");
                    cJSON_AddNumberToObject(root, "channel", item.rx_ctrl.channel);
                    cJSON_AddNumberToObject(root, "rssi_dbm", item.rx_ctrl.rssi);

                    // Extract SSID
                    char ssid[33] = {0};
                    int ssid_pos = 36;
                    while (ssid_pos + 2 < len)
                    {
                        uint8_t ssid_eid = p[ssid_pos];
                        uint8_t ssid_elen = p[ssid_pos + 1];
                        if (ssid_pos + 2 + ssid_elen > len)
                            break;
                        if (ssid_eid == 0x00)
                        { // SSID Element ID is 0
                            int copy_len = (ssid_elen < 32) ? ssid_elen : 32;
                            memcpy(ssid, p + ssid_pos + 2, copy_len);
                            ssid[copy_len] = '\0';
                            break;
                        }
                        ssid_pos += 2 + ssid_elen;
                    }
                    cJSON_AddStringToObject(root, "ssid", strlen(ssid) ? ssid : "");

                    // Extract Source MAC Address (bytes 10-15 in the 802.11 frame)
                    char mac_str[18];
                    snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
                             p[10], p[11], p[12], p[13], p[14], p[15]);
                    cJSON_AddStringToObject(root, "source_mac", mac_str);

                    uint8_t counter = data[4];
                    uint8_t msg_size = data[6];  // Expected 25 bytes per message block
                    uint8_t msg_count = data[7]; // Number of message blocks

                    cJSON_AddNumberToObject(root, "message_counter", counter);
                    cJSON_AddNumberToObject(root, "total_messages", msg_count);

                    if (msg_size != 25)
                    {
                        ESP_LOGW(TAG, "Warning: Non-standard message size %d for DJI Remote ID IE.", msg_size);
                        cJSON_AddStringToObject(root, "warning", "Non-standard message size");
                        cJSON_Delete(root);
                        break; // Skip to next packet
                    }

                    if (elen < 8 + msg_size * msg_count)
                    {
                        ESP_LOGW(TAG, "Warning: IE too short for %d messages. Expected %d bytes, got %d.",
                                 msg_count, 8 + msg_size * msg_count, elen);
                        cJSON_AddStringToObject(root, "warning", "IE too short for messages");
                        cJSON_Delete(root);
                        break; // Skip to next packet
                    }

                    cJSON *blocks_array = cJSON_CreateArray();
                    if (blocks_array == NULL)
                    {
                        ESP_LOGE(TAG, "Failed to create cJSON array for blocks.");
                        cJSON_Delete(root);
                        break; // Skip to next packet
                    }
                    cJSON_AddItemToObject(root, "message_blocks", blocks_array);

                    // Parse each 25-byte message block
                    const uint8_t *block_data = data + 8; // Start of the first message block
                    for (int i = 0; i < msg_count; i++)
                    {
                        uint8_t header = block_data[0];
                        uint8_t msg_type = (header >> 4) & 0x0F;

                        switch (msg_type)
                        {
                        case 0: // Basic ID
                            parse_basic_id_and_add_json(blocks_array, block_data);
                            break;
                        case 1: // Location/Vector
                            parse_location_and_add_json(blocks_array, block_data);
                            break;
                        case 4: // System
                            parse_system_and_add_json(blocks_array, block_data);
                            break;
                        // Add other message types if needed
                        default:
                            parse_unknown_block_and_add_json(blocks_array, block_data, msg_type);
                            break;
                        }
                        block_data += msg_size; // Move to the next message block
                    }

                    char *json_string = cJSON_PrintUnformatted(root); // Generate compact JSON string
                    if (json_string != NULL)
                    {
                        // Print to console
                        ESP_LOGI(TAG, "==================== WIFI_DRONE: UAV Remote ID Detected ====================");
                        ESP_LOGI(TAG, "JSON Output: %s", json_string);
                        ESP_LOGI(TAG, "============================================================================");

                        // Forward the JSON string over UART1
                        uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
                        uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // Add a newline for separation

                        free(json_string); // Free the string allocated by cJSON_PrintUnformatted
                    }
                    else
                    {
                        ESP_LOGE(TAG, "Failed to print cJSON object for Wi-Fi data.");
                    }

                    cJSON_Delete(root); // Free the cJSON object and all its children
                    break;              // Processed one DJI IE, move to next Wi-Fi packet
                }
            }
            pos += 2 + elen; // Move to the next IE
        }

        // Print statistics every 10 seconds
        TickType_t now = xTaskGetTickCount();
        if (now - stats_timer >= pdMS_TO_TICKS(10000))
        {
            ESP_LOGI(TAG, "Stats: %lu total, %lu Remote ID packets in 10s",
                     (unsigned long)total_packets, (unsigned long)valid_packets);
            total_packets = valid_packets = 0;
            stats_timer = now;
        }
    }
}

static void buzzer_control_task(void *arg)
{
    const TickType_t DETECTION_TIMEOUT_MS = pdMS_TO_TICKS(3000);

    for (;;)
    {
        TickType_t current_tick = xTaskGetTickCount();
        // beep_enabled=true
        if (beep_enabled && drone_detected_flag &&
            (current_tick - last_drone_detection_tick) < DETECTION_TIMEOUT_MS)
        {
            buzzer_on();
            vTaskDelay(BUZZER_ON_DURATION_MS);
            buzzer_off();
            vTaskDelay(BUZZER_OFF_DURATION_MS);
        }
        else
        {
            // 蜂鸣器被禁用或没有检测到无人机信号
            buzzer_off();
            if (drone_detected_flag && (current_tick - last_drone_detection_tick) >= DETECTION_TIMEOUT_MS)
            {
                drone_detected_flag = false; // 重置检测标志
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

// --- UART Initialization ---
void init_uarts(void)
{
    uart_config_t uart2_config = {0};
    uart2_config.baud_rate = UART_BAUD_RATE;
    uart2_config.data_bits = UART_DATA_8_BITS;
    uart2_config.parity = UART_PARITY_DISABLE;
    uart2_config.stop_bits = UART_STOP_BITS_1;
    uart2_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    uart2_config.source_clk = UART_SCLK_DEFAULT;

    ESP_ERROR_CHECK(uart_driver_install(UART2_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart2_queue, 0));
    ESP_ERROR_CHECK(uart_param_config(UART2_NUM, &uart2_config));
    ESP_ERROR_CHECK(uart_set_pin(UART2_NUM, UART_PIN_NO_CHANGE, UART2_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(TAG, "UART2 driver installed for RX on GPIO%d", UART2_RX_PIN);

    uart_config_t forward_uart_config = {0};
    forward_uart_config.baud_rate = UART1_BAUD_RATE;
    forward_uart_config.data_bits = UART_DATA_8_BITS;
    forward_uart_config.parity = UART_PARITY_DISABLE;
    forward_uart_config.stop_bits = UART_STOP_BITS_1;
    forward_uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    forward_uart_config.source_clk = UART_SCLK_DEFAULT;

    // 增加RX缓冲区和队列支持
    ESP_ERROR_CHECK(uart_driver_install(FORWARD_UART_NUM, UART_BUF_SIZE, UART_BUF_SIZE, 10, &uart1_at_queue, 0));
    ESP_ERROR_CHECK(uart_param_config(FORWARD_UART_NUM, &forward_uart_config));
    ESP_ERROR_CHECK(uart_set_pin(FORWARD_UART_NUM, FORWARD_UART_TX_PIN, FORWARD_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(TAG, "UART1 driver installed for TX on GPIO%d and RX on GPIO%d", FORWARD_UART_TX_PIN, FORWARD_UART_RX_PIN);
}

// --- USB Initialization ---
void init_usb_host(void)
{
    // Create semaphore and queue for USB
    device_disconnected_sem = xSemaphoreCreateBinary();
    if (device_disconnected_sem == NULL)
    {
        ESP_LOGE(TAG, "Failed to create device_disconnected_sem");
        return;
    }

    usb_rx_queue = xQueueCreate(USB_RX_QUEUE_LENGTH, sizeof(usb_data_packet_t));
    if (usb_rx_queue == NULL)
    {
        ESP_LOGE(TAG, "Failed to create usb_rx_queue");
        return;
    }

    ESP_LOGI(TAG, "Installing USB Host driver.");
    usb_host_config_t host_config = {0}; // Initialize all members to zero
    host_config.skip_phy_setup = false;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;
    ESP_ERROR_CHECK(usb_host_install(&host_config));

    ESP_LOGI(TAG, "Installing CDC-ACM driver.");
    ESP_ERROR_CHECK(cdc_acm_host_install(NULL));

    // Register VCP drivers
    VCP::register_driver<FT23x>();
    VCP::register_driver<CP210x>();
    VCP::register_driver<CH34x>();
    ESP_LOGI(TAG, "USB VCP drivers (FT23x, CP210x, CH34x) registered.");
}

// --- Main Application ---
extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Drone Detection Combo Application with USB Host Starting...");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    beep_enabled = load_beep_status();
    ESP_LOGI(TAG, "Initial beep status: %s", beep_enabled ? "ENABLED" : "DISABLED");

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    init_uarts();

    init_usb_host();

    buzzer_init();
    // Initialize Wi-Fi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Create Wi-Fi packet queue
    pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
    if (!pkt_queue)
    {
        ESP_LOGE(TAG, "Failed to create packet queue for Wi-Fi sniffer");
        return;
    }

    // Set promiscuous mode for Wi-Fi
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));

    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT // Only capture management frames (where beacons reside)
    };
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

    // Create tasks
    xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 12, NULL);
    xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
    xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
    xTaskCreate(buzzer_control_task, "buzzer_control_task", 2048, NULL, 6, NULL);

    // 创建AT指令处理任务
    BaseType_t task_created_at = xTaskCreate(uart1_at_command_task, "uart1_at_task", 4096, NULL, 11, NULL);
    if (task_created_at != pdTRUE)
    {
        ESP_LOGE(TAG, "Failed to create uart1_at_command_task");
        return;
    }
    ESP_LOGI(TAG, "AT command task created successfully.");

    // USB Host tasks
    BaseType_t task_created = xTaskCreate(usb_lib_task, "usb_lib", USB_LIB_TASK_STACK_SIZE, NULL, 8, NULL);
    if (task_created != pdTRUE)
    {
        ESP_LOGE(TAG, "Failed to create usb_lib_task");
        return;
    }

    task_created = xTaskCreate(usb_rx_task, "usb_rx_task", 4096, NULL, 9, NULL);
    if (task_created != pdTRUE)
    {
        ESP_LOGE(TAG, "Failed to create usb_rx_task");
        return;
    }

    task_created = xTaskCreate(usb_connection_task, "usb_connection_task", 8192, NULL, 7, NULL);
    if (task_created != pdTRUE)
    {
        ESP_LOGE(TAG, "Failed to create usb_connection_task");
        return;
    }

    ESP_LOGI(TAG, "All tasks created successfully. System is running.");
}