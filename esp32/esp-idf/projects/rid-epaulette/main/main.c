#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h> // For toupper
#include <inttypes.h> // For PRIu32

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi_types.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "led_strip.h" // For RGB LED control
#include "esp_timer.h" // For power control long press timer

// 引入 cJSON 库
#include "cJSON.h"

// --- Common TAG ---
static const char *MAIN_TAG = "DRONE_DETECTOR_COMBO";
static const char *POWER_TAG = "POWER_CONTROL"; // For power control specific logs

// --- UART Configuration ---
// UART2 for receiving from detection board
#define UART2_NUM UART_NUM_2
#define UART2_TX_PIN (GPIO_NUM_15) // Change this to your actual pin
#define UART2_RX_PIN (GPIO_NUM_16) // Change this to your actual pin

// UART1 for forwarding processed data
#define FORWARD_UART_NUM UART_NUM_1
#define FORWARD_UART_TX_PIN (GPIO_NUM_17) // Change this to your actual pin
#define FORWARD_UART_RX_PIN (GPIO_NUM_18) // Change this to your actual pin, or UART_PIN_NO_CHANGE if not used for RX

#define UART_BAUD_RATE 115200
#define UART1_BAUD_RATE 9600
#define UART_BUF_SIZE (1024)
#define LINE_BUF_SIZE (128)

// --- Buzzer Configuration ---
#define BUZZER_GPIO GPIO_NUM_4 // 蜂鸣器连接的GPIO引脚
// 蜂鸣器开启和关闭的持续时间 (为了实现“滴”声效果)
#define BUZZER_ON_DURATION_MS pdMS_TO_TICKS(200) // 蜂鸣器鸣叫时长 (200毫秒)
#define BUZZER_OFF_DURATION_MS pdMS_TO_TICKS(800) // 蜂鸣器间隔时长 (800毫秒)

// --- Vibration Motor Configuration ---
#define VIBRATION_MOTOR_GPIO GPIO_NUM_9 // 震动电机连接的GPIO引脚
#define VIBRATION_ON_DURATION_MS pdMS_TO_TICKS(500) // 震动时长
#define VIBRATION_OFF_DURATION_MS pdMS_TO_TICKS(500) // 停止时长

// --- RGB LED Configuration ---
#define LED_STRIP_USE_DMA 0 // Set to 1 to use DMA for driving the LED strip, 0 otherwise
#if LED_STRIP_USE_DMA
#define LED_STRIP_LED_COUNT 256
#define LED_STRIP_MEMORY_BLOCK_WORDS 1024
#else
#define LED_STRIP_LED_COUNT 1
#define LED_STRIP_MEMORY_BLOCK_WORDS 0
#endif
#define LED_STRIP_GPIO_PIN 5
#define LED_STRIP_RMT_RES_HZ (10 * 1000 * 1000)

// --- Power Control Configuration ---
#define KEY_BAT_GPIO GPIO_NUM_6     // 按键连接的GPIO引脚
#define BAT_CONTROL_GPIO GPIO_NUM_7 // 控制电源通断的GPIO引脚
#define LONG_PRESS_THRESHOLD_MS 3000 // 长按检测的阈值（毫秒）

// --- Global Flags and Handles ---
// 用于指示是否检测到无人机信号的全局标志
static volatile bool drone_detected_flag = false;
// 用于记录最后一次检测到无人机信号的时间
static TickType_t last_drone_detection_tick = 0;
// RGB LED句柄
static led_strip_handle_t led_strip_handle;

// Power control specific global variables
static QueueHandle_t gpio_evt_queue = NULL;
esp_timer_handle_t long_press_timer = NULL;
volatile bool key_bat_pressed = false; // 标记按键是否被按下

// 定义电源状态
typedef enum {
    POWER_OFF,
    POWER_ON
} power_state_t;

static volatile power_state_t current_power_state = POWER_OFF; // 初始为关机状态

// --- DJI Model Identification based on Serial Number ---
typedef struct {
    const char *prefix;
    const char *model_name;
} dji_prefix_to_model_t;

// 此映射表根据您提供的Python脚本转换而来
// This mapping is derived from the provided Python script.
static const dji_prefix_to_model_t dji_prefix_map[] = {
    {"1Z", "Matrice 300 RTK"}, {"3H", "Matrice 300 RTK"},
    {"M6", "Matrice 600 系列"}, {"M8", "Matrice 600 系列"},
    {"05", "AGRAS MG-1 系列"}, {"08", "AGRAS MG-1 系列"}, {"0C", "AGRAS MG-1 系列"},
    {"0D", "AGRAS MG-1 系列"}, {"0Y", "AGRAS MG-1 系列"}, {"DA", "AGRAS MG-1 系列"},
    {"DI", "AGRAS MG-1 系列"}, {"12", "AGRAS MG-1 系列"}, {"14", "AGRAS MG-1 系列"},
    {"17", "AGRAS MG-1 系列"},
    {"45", "AGRAS T10"}, {"3T", "AGRAS T10"}, {"3U", "AGRAS T10"}, {"4V", "AGRAS T10"},
    {"15", "Avata"}, // 注意: "15" 被多个型号共用，将以第一个匹配为准
    {"37", "FPV／Goggles"}, {"0D", "FPV／Goggles"}, {"0F", "FPV／Goggles"},
    {"FH", "Inspire 1 系列"}, {"W1", "Inspire 1 系列"}, {"W2", "Inspire 1 系列"},
    {"03", "Inspire 1 系列"}, {"04", "Inspire 1 系列"},
    {"EB", "Inspire 2"}, {"EH", "Inspire 2"}, {"FA", "Inspire 2"}, {"FB", "Inspire 2"},
    {"FC", "Inspire 2"}, {"HI", "Inspire 2"}, {"IA", "Inspire 2"}, {"09", "Inspire 2"},
    {"0A", "Inspire 2"}, {"0D", "Inspire 2"},
    {"15", "Inspire 3"},
    {"DK", "Matrice 100"}, {"ED", "Matrice 100"}, {"EK", "Matrice 100"},
    {"FJ", "Matrice 100"}, {"M0", "Matrice 100"}, {"P0", "Matrice 100"},
    {"04", "Matrice 100"},
    {"1D", "Matrice 200/210 系列"}, {"1G", "Matrice 200/210 系列"},
    {"FI", "Matrice 200/210 系列"}, {"GF", "Matrice 200/210 系列"},
    {"09", "Matrice 200/210 系列"}, {"0F", "Matrice 200/210 系列"},
    {"0G", "Matrice 200/210 系列"}, {"0N", "Matrice 200/210 系列"},
    {"17", "Matrice 200/210 系列"},
    {"15", "Matrice 30"},
    {"0K", "Mavic 2 系列"}, {"0M", "Mavic 2 系列"}, {"0P", "Mavic 2 系列"},
    {"12", "Mavic 2 系列"}, {"13", "Mavic 2 系列"}, {"16", "Mavic 2 系列"},
    {"1A", "Mavic 2 系列"}, {"27", "Mavic 2 系列"}, {"29", "Mavic 2 系列"},
    {"4G", "Mavic 2 系列"}, {"FJ", "Mavic 2 系列"}, {"FK", "Mavic 2 系列"},
    {"GD", "Mavic 2 系列"}, {"IA", "Mavic 2 系列"}, {"ID", "Mavic 2 系列"},
    {"SM", "Mavic 2 系列"}, {"YC", "Mavic 2 系列"},
    {"15", "Mavic 3/3 Cine/3E/3T"}, {"45", "Mavic 3/3 Cine/3E/3T"},
    {"4E", "Mavic 3/3 Cine/3E/3T"}, {"56", "Mavic 3/3 Cine/3E/3T"},
    {"0K", "Mavic Air 系列"}, {"15", "Mavic Air 系列"}, {"1W", "Mavic Air 系列"},
    {"3N", "Mavic Air 系列"}, {"3Y", "Mavic Air 系列"},
    {"1S", "Mavic Mini/ Mini 2 系列"}, {"1T", "Mavic Mini/ Mini 2 系列"},
    {"1U", "Mavic Mini/ Mini 2 系列"}, {"1W", "Mavic Mini/ Mini 2 系列"},
    {"37", "Mavic Mini/ Mini 2 系列"}, {"39", "Mavic Mini/ Mini 2 系列"},
    {"48", "Mavic Mini/ Mini 2 系列"}, {"3N", "Mavic Mini/ Mini 2 系列"},
    {"3Q", "Mavic Mini/ Mini 2 系列"}, {"5D", "Mavic Mini/ Mini 2 系列"},
    {"5F", "Mavic Mini/ Mini 2 系列"}, {"HH", "Mavic Mini/ Mini 2 系列"},
    {"HI", "Mavic Mini/ Mini 2 系列"}, {"HK", "Mavic Mini/ Mini 2 系列"},
    {"JF", "Mavic Mini/ Mini 2 系列"}, {"JH", "Mavic Mini/ Mini 2 系列"},
    {"YC", "Mavic Mini/ Mini 2 系列"},
    {"08", "Mavic Pro/Pro Platinum"}, {"09", "Mavic Pro/Pro Platinum"},
    {"1S", "Mini SE"}, {"1T", "Mini SE"}, {"3Q", "Mini SE"}, {"3T", "Mini SE"},
    {"4A", "Mini SE"}, {"4C", "Mini SE"}, {"4D", "Mini SE"}, {"4G", "Mini SE"},
    {"YC", "Mini SE"},
    {"6C", "Mini 2 SE"},
    {"07", "Phantom 2"},
    {"0J", "Phantom 3 全系列"}, {"GA", "Phantom 3 全系列"}, {"GB", "Phantom 3 全系列"},
    {"HG", "Phantom 3 全系列"}, {"P5", "Phantom 3 全系列"}, {"P7", "Phantom 3 全系列"},
    {"03", "Phantom 3 全系列"}, {"06", "Phantom 3 全系列"}, {"07", "Phantom 3 全系列"},
    {"08", "Phantom 3 全系列"},
    {"0U", "Phantom 4 全系列"}, {"0V", "Phantom 4 全系列"}, {"0Y", "Phantom 4 全系列"},
    {"0Z", "Phantom 4 全系列"}, {"11", "Phantom 4 全系列"}, {"18", "Phantom 4 全系列"},
    {"1U", "Phantom 4 全系列"}, {"37", "Phantom 4 全系列"}, {"04", "Phantom 4 全系列"},
    {"07", "Phantom 4 全系列"}, {"08", "Phantom 4 全系列"}, {"0A", "Phantom 4 全系列"},
    {"0B", "Phantom 4 全系列"}, {"0D", "Phantom 4 全系列"}, {"0H", "Phantom 4 全系列"},
    {"0A", "Spark"}, {"0B", "Spark"}, {"0C", "Spark"},
    {"0T", "Tello"},
    {"0Q", "Wind 系列"}, {"20", "Wind 系列"}, {"06", "Wind 系列"},
    {"895", "DJI Air 3S"},
};

/**
 * @brief 根据序列号识别大疆无人机型号
 * @param sn_in 输入的原始序列号 (UAS ID)
 * @return const char* 返回识别出的机型系列名称，如果无法识别则返回 "未知机型"
 */
const char* identify_dji_model(const char *sn_in) {
    if (sn_in == NULL || strlen(sn_in) == 0) {
        return "未知机型";
    }

    // 创建一个可修改的、大写的序列号副本以进行处理
    // UAS ID 最长为20个字符，但为 "1581F" 等前缀留出更多缓冲区
    char sn_work[40] = {0};
    strncpy(sn_work, sn_in, sizeof(sn_work) - 1);

    // 转换为大写
    for (int i = 0; sn_work[i]; i++) {
        sn_work[i] = toupper((unsigned char)sn_work[i]);
    }

    char *core = sn_work;

    // 1. 处理 "1581F" Remote ID 前缀
    if (strncmp(core, "1581F", 5) == 0) {
        core = core + 5;
        // 如果存在，移除结尾的 '0'
        int core_len = strlen(core);
        if (core_len > 0 && core[core_len - 1] == '0') {
            core[core_len - 1] = '\0'; // 临时将字符串在 '0' 之前结束
        }
    }

    // 2. 遍历映射表，查找匹配的前缀
    int map_size = sizeof(dji_prefix_map) / sizeof(dji_prefix_to_model_t);
    for (int i = 0; i < map_size; i++) {
        const char *pfx = dji_prefix_map[i].prefix;
        if (strncmp(core, pfx, strlen(pfx)) == 0) {
            return dji_prefix_map[i].model_name; // 找到匹配项
        }
    }

    // 3. 如果没有找到匹配项
    return "未知机型";
}
// --- End of DJI Model Identification ---

// --- Drone Detection Board Data Parsing ---
// typedef struct {
//     uint8_t type_code;
//     const char* description;
// } drone_type_map_t;

// drone_type_map_t drone_type_mappings[] = {
//     {0x01, "DJI LB Copter (P3A/P, P4/A/P, Inspire 1/2, M200)"},
//     {0x02, "DJI OCU Copter (Mavic/Pro, P4P V2, M2/Pro, Air2, Mini3, M30)"},
//     {0x03, "DJI Special (P4RTK)"},
//     {0x04, "DJI Special (MINI2)"},
//     {0x05, "DJI O3+ Copter (Mavic 3, AVATA)"},
//     {0x06, "DJI O3 Copter (FPV, Air2S, Mini3Pro)"},
//     {0x07, "DJI O4 Copter"},
//     {0x10, "SkyLink (AUTEL EVO2)"},
//     {0x11, "SkyLink (AUTEL LITE/NANO)"},
//     {0x12, "SkyLink (AUTEL EVO2 PRO)"},
//     {0x20, "FM Analog Video (DIY FPV)"},
//     {0x30, "WiFi Copter (P3S, SPARK, TELLO, PARROT)"},
//     {0x00, "Unidentified"}
// };

// const char* get_drone_description(uint8_t type_code) {
//     for (size_t i = 0; i < sizeof(drone_type_mappings) / sizeof(drone_type_mappings[0]); ++i) {
//         if (drone_type_mappings[i].type_code == type_code) {
//             return drone_type_mappings[i].description;
//         }
//     }
//     return "Unknown Type";
// }

// --- Buzzer Control Functions ---
// 初始化蜂鸣器GPIO
void buzzer_init(void) {
    gpio_reset_pin(BUZZER_GPIO);
    /* Set the GPIO as a push/pull output mode */
    gpio_set_direction(BUZZER_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_GPIO, 0); // 初始状态确保蜂鸣器关闭
    ESP_LOGI(MAIN_TAG, "Buzzer GPIO%d initialized.", BUZZER_GPIO);
}

// 开启蜂鸣器
void buzzer_on(void) {
    gpio_set_level(BUZZER_GPIO, 1);
    // ESP_LOGI(MAIN_TAG, "Buzzer ON.");
}

// 关闭蜂鸣器
void buzzer_off(void) {
    gpio_set_level(BUZZER_GPIO, 0);
    // ESP_LOGI(MAIN_TAG, "Buzzer OFF.");
}

// --- Vibration Motor Control Functions ---
// 初始化震动电机GPIO
void vibration_motor_init(void) {
    gpio_reset_pin(VIBRATION_MOTOR_GPIO);
    gpio_set_direction(VIBRATION_MOTOR_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(VIBRATION_MOTOR_GPIO, 0); // 初始状态确保震动电机关闭
    ESP_LOGI(MAIN_TAG, "Vibration Motor GPIO%d initialized.", VIBRATION_MOTOR_GPIO);
}

// 开启震动电机
void vibration_motor_on(void) {
    gpio_set_level(VIBRATION_MOTOR_GPIO, 1);
    // ESP_LOGI(MAIN_TAG, "Vibration Motor ON.");
}

// 关闭震动电机
void vibration_motor_off(void) {
    gpio_set_level(VIBRATION_MOTOR_GPIO, 0);
    // ESP_LOGI(MAIN_TAG, "Vibration Motor OFF.");
}

// --- RGB LED Control Functions ---
led_strip_handle_t configure_led(void) {
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_STRIP_GPIO_PIN,
        .max_leds = LED_STRIP_LED_COUNT,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags = {
            .invert_out = false,
        }
    };
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = LED_STRIP_RMT_RES_HZ,
        .mem_block_symbols = LED_STRIP_MEMORY_BLOCK_WORDS,
        .flags = {
            .with_dma = LED_STRIP_USE_DMA,
        }
    };
    led_strip_handle_t led_strip;
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    ESP_LOGI(MAIN_TAG, "Created LED strip object with RMT backend");
    return led_strip;
}

void set_led_color(uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < LED_STRIP_LED_COUNT; i++) {
        ESP_ERROR_CHECK(led_strip_set_pixel(led_strip_handle, i, r, g, b));
    }
    ESP_ERROR_CHECK(led_strip_refresh(led_strip_handle));
}

void clear_led() {
    ESP_ERROR_CHECK(led_strip_clear(led_strip_handle));
}


// --- UART Data Processing and Forwarding ---
// static QueueHandle_t uart2_queue;
// static char uart2_line_buffer[LINE_BUF_SIZE];
// static int uart2_line_buffer_idx = 0;

// static void process_and_forward_uart_data(const char *data_line) {
//     ESP_LOGD(MAIN_TAG, "Raw data from UART2: [%s]", data_line);

//     if (strlen(data_line) < 15 || data_line[0] != 'F' || data_line[5] != 'R' || data_line[9] != 'T' || data_line[12] != 'C') {
//         ESP_LOGW(MAIN_TAG, "Invalid UART2 data format: %s", data_line);
//         return;
//     }

//     char freq_str[5] = {0};
//     char rssi_str[4] = {0};
//     char type_str[3] = {0};
//     char c_val_str[4] = {0};

//     strncpy(freq_str, data_line + 1, 4);
//     strncpy(rssi_str, data_line + 6, 3);
//     strncpy(type_str, data_line + 10, 2);
//     strncpy(c_val_str, data_line + 13, 3);

//     int freq = atoi(freq_str);
//     int rssi = atoi(rssi_str);
//     uint8_t type_code = (uint8_t)strtol(type_str, NULL, 16);

//     const char* type_desc = get_drone_description(type_code);

//     // 构建 JSON 对象
//     cJSON *root = cJSON_CreateObject();
//     if (root == NULL) {
//         ESP_LOGE(MAIN_TAG, "Failed to create cJSON object for UART data.");
//         return;
//     }

//     cJSON_AddStringToObject(root, "source", "UART_DRONE");
//     cJSON_AddNumberToObject(root, "freq_mhz", freq);
//     cJSON_AddNumberToObject(root, "rssi", rssi);
//     cJSON_AddStringToObject(root, "type_hex", type_str); // Preserve original hex string
//     cJSON_AddStringToObject(root, "type_desc", type_desc);
//     cJSON_AddStringToObject(root, "raw_c", c_val_str);

//     char *json_string = cJSON_PrintUnformatted(root); // 生成紧凑的 JSON 字符串
//     if (json_string == NULL) {
//         ESP_LOGE(MAIN_TAG, "Failed to print cJSON object for UART data.");
//         cJSON_Delete(root);
//         return;
//     }

//     ESP_LOGI(MAIN_TAG, "Processed UART Data (JSON): %s", json_string);
//     uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
//     uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // 添加换行符

//     // 如果通过UART检测到无人机信号，设置标志并更新时间
//     if (freq > 0 || rssi != 0 || type_code != 0x00) { // 假设任何非默认值表示检测到
//         drone_detected_flag = true;
//         last_drone_detection_tick = xTaskGetTickCount();
//         ESP_LOGI(MAIN_TAG, "Drone detected via UART! Setting flag.");
//     }

//     cJSON_Delete(root); // 释放 cJSON 对象及其所有子项
//     free(json_string); // 释放 cJSON_PrintUnformatted 分配的内存
// }

// static void uart2_rx_task(void *arg) {
//     uart_event_t event;
//     uint8_t *data_tmp = (uint8_t *)malloc(UART_BUF_SIZE);
//     if (data_tmp == NULL) {
//         ESP_LOGE(MAIN_TAG, "Failed to allocate memory for UART data buffer");
//         vTaskDelete(NULL);
//         return;
//     }
//     ESP_LOGI(MAIN_TAG, "UART2 RX task started.");
//     for (;;) {
//         if (xQueueReceive(uart2_queue, (void *)&event, (TickType_t)portMAX_DELAY)) {
//             switch (event.type) {
//             case UART_DATA:
//                 {
//                     int len = uart_read_bytes(UART2_NUM, data_tmp, event.size, portMAX_DELAY);
//                     if (len > 0) {
//                         for (int i = 0; i < len; i++) {
//                             if (data_tmp[i] == '\n' && uart2_line_buffer_idx > 0 && uart2_line_buffer[uart2_line_buffer_idx - 1] == '\r') {
//                                 uart2_line_buffer[uart2_line_buffer_idx - 1] = '\0';
//                                 process_and_forward_uart_data(uart2_line_buffer);
//                                 uart2_line_buffer_idx = 0;
//                             } else if (uart2_line_buffer_idx < LINE_BUF_SIZE - 1) {
//                                 uart2_line_buffer[uart2_line_buffer_idx++] = data_tmp[i];
//                             } else {
//                                 ESP_LOGW(MAIN_TAG, "Line buffer overflow, discarding line from UART2.");
//                                 uart2_line_buffer_idx = 0;
//                             }
//                         }
//                     }
//                 }
//                 break;
//             case UART_FIFO_OVF:
//                 ESP_LOGW(MAIN_TAG, "UART2 HW FIFO overflow");
//                 uart_flush_input(UART2_NUM);
//                 xQueueReset(uart2_queue);
//                 uart2_line_buffer_idx = 0;
//                 break;
//             case UART_BUFFER_FULL:
//                 ESP_LOGW(MAIN_TAG, "UART2 Ring Buffer full");
//                 uart_flush_input(UART2_NUM);
//                 xQueueReset(uart2_queue);
//                 uart2_line_buffer_idx = 0;
//                 break;
//             default:
//                 ESP_LOGW(MAIN_TAG, "Unhandled UART2 event type: %d", event.type);
//                 uart2_line_buffer_idx = 0;
//                 break;
//             }
//         }
//     }
//     free(data_tmp);
//     vTaskDelete(NULL);
// }

// --- WiFi Sniffer Configuration ---
static QueueHandle_t pkt_queue;

#define MAX_PKT_SIZE 512

// DJI Vendor IE Identifier
#define DJI_OUI_0 0xFA
#define DJI_OUI_1 0x0B
#define DJI_OUI_2 0xBC
#define DJI_VENDOR_TYPE 0x0D

typedef struct {
    uint16_t len;
    wifi_pkt_rx_ctrl_t rx_ctrl;
    uint8_t payload[MAX_PKT_SIZE];
} pkt_item_t;

// Promiscuous callback
static void sniffer_cb(void* buf, wifi_promiscuous_pkt_type_t type) {
    if (type != WIFI_PKT_MGMT) return;

    const wifi_promiscuous_pkt_t *pkt = buf;
    if (!pkt || pkt->rx_ctrl.sig_len > MAX_PKT_SIZE) return;

    pkt_item_t item;
    item.len = pkt->rx_ctrl.sig_len;
    item.rx_ctrl = pkt->rx_ctrl;
    memcpy(item.payload, pkt->payload, item.len);

    BaseType_t woke = pdFALSE;
    if (xQueueSendFromISR(pkt_queue, &item, &woke) != pdTRUE) {
        // If queue is full, make space by dropping the oldest item
        pkt_item_t dummy;
        xQueueReceiveFromISR(pkt_queue, &dummy, NULL);
        xQueueSendFromISR(pkt_queue, &item, &woke);
    }
    if (woke) portYIELD_FROM_ISR();
}

// Channel hopping task
static void channel_hop_task(void *pv) {
    const int chs[] = {1, 6, 11};
    int idx = 0;
    while (1) {
        esp_wifi_set_channel(chs[idx], WIFI_SECOND_CHAN_NONE);
        vTaskDelay(pdMS_TO_TICKS(400));
        idx = (idx + 1) % 3;
    }
}

// Helper to append formatted strings to a cJSON array
static void add_json_block_common(cJSON *parent_array, const uint8_t *data, const char *block_name, uint8_t msg_type, uint8_t version) {
    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;
    cJSON_AddStringToObject(block_obj, "block_type", block_name);
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddItemToArray(parent_array, block_obj);
}

// Parse Basic ID Block and add to JSON
static void parse_basic_id_and_add_json(cJSON *blocks_array, const uint8_t *data) {
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;

    uint8_t id_ua_type = data[1];
    uint8_t id_type = (id_ua_type >> 4) & 0x0F;
    uint8_t ua_type = id_ua_type & 0x0F;

    char uas_id[21] = {0};
    memcpy(uas_id, data + 2, 20);
    // Trim trailing nulls/spaces if any (and other non-printable chars)
    for (int i = 19; i >= 0; i--) {
        if (uas_id[i] == 0 || uas_id[i] == ' ' || !isprint((unsigned char)uas_id[i])) {
            uas_id[i] = 0;
        } else {
            break;
        }
    }

    const char *id_type_str[] = {"None", "Serial Number", "CAA Registration ID", "UTM ID", "Specific Session ID", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
    const char *ua_type_str[] = {"None", "Aeroplane", "Multirotor", "Helicopter", "Gyroplane", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;

    cJSON_AddStringToObject(block_obj, "block_type", "Basic ID");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddNumberToObject(block_obj, "id_type_code", id_type);
    cJSON_AddStringToObject(block_obj, "id_type_desc", id_type_str[id_type]);
    cJSON_AddNumberToObject(block_obj, "ua_type_code", ua_type);
    cJSON_AddStringToObject(block_obj, "ua_type_desc", ua_type_str[ua_type]);
    cJSON_AddStringToObject(block_obj, "uas_id", strlen(uas_id) > 0 ? uas_id : "");

    // --- NEW: DJI Model Identification Logic ---
    if (strlen(uas_id) > 0) {
        const char* model_name = identify_dji_model(uas_id);
        const char* brand_name = "未知品牌"; // Default brand

        // If the model was identified from our list, it's a DJI drone.
        // Also check for the "1581" prefix as a primary indicator for DJI Remote ID.
        if (strcmp(model_name, "未知机型") != 0 || strncmp(uas_id, "1581", 4) == 0) {
             brand_name = "大疆 (DJI)";
        }
        
        // Add drone brand and model to the JSON object
        cJSON_AddStringToObject(block_obj, "drone_brand", brand_name);
        cJSON_AddStringToObject(block_obj, "drone_model", model_name);
    } else {
        cJSON_AddStringToObject(block_obj, "drone_brand", "未知品牌");
        cJSON_AddStringToObject(block_obj, "drone_model", "未知机型");
    }
    // --- END of new logic ---

    cJSON_AddItemToArray(blocks_array, block_obj);
}


// Parse Location/Vector Block and add to JSON
static void parse_location_and_add_json(cJSON *blocks_array, const uint8_t *data) {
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
    float vert_speed_factor = 0.5f; // m/s
    float alt_factor = 0.5f; // m
    float coord_factor = 10000000.0; // degrees

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;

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
static void parse_system_and_add_json(cJSON *blocks_array, const uint8_t *data) {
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
    float alt_factor = 0.5f; // m
    float coord_factor = 10000000.0; // degrees

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;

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
static void parse_unknown_block_and_add_json(cJSON *blocks_array, const uint8_t *data, uint8_t msg_type) {
    char hex_str[76] = {0}; // 25 bytes * 3 chars/byte + 1 for null
    for (int i = 0; i < 25; i++) {
        sprintf(hex_str + i*3, "%02X ", data[i]);
    }
    hex_str[75] = '\0'; // Ensure null termination

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;

    cJSON_AddStringToObject(block_obj, "block_type", "Unknown");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddStringToObject(block_obj, "raw_data_hex", hex_str);

    cJSON_AddItemToArray(blocks_array, block_obj);
}


static void sniffer_task(void *pv) {
    pkt_item_t item;
    uint32_t total_packets = 0;
    uint32_t valid_packets = 0;
    TickType_t stats_timer = xTaskGetTickCount();

    for (;;) {
        if (xQueueReceive(pkt_queue, &item, pdMS_TO_TICKS(100)) != pdTRUE) {
            continue;
        }

        total_packets++;
        const uint8_t *p = item.payload;
        int len = item.len;

        // Check for Beacon frame
        if (len < 36 || (p[0] & 0xFC) != 0x80) { // Frame Control, bits 2,3 = 00 (management frame)
            continue;
        }

        // Search for DJI Vendor IE (Element ID 0xDD)
        int pos = 36; // Start searching after fixed-length beacon frame components

        while (pos + 2 < len) {
            uint8_t eid = p[pos];       // Element ID
            uint8_t elen = p[pos + 1]; // Element Length

            if (pos + 2 + elen > len) break; // Ensure element data fits within packet

            if (eid == 0xDD && elen >= 7) { // Vendor Specific IE (0xDD) and minimum length for OUI + Type
                const uint8_t *data = p + pos + 2; // Pointer to IE data (after EID and Length)

                // Check for DJI OUI and Vendor Type
                if (data[0] == DJI_OUI_0 && data[1] == DJI_OUI_1 &&
                    data[2] == DJI_OUI_2 && data[3] == DJI_VENDOR_TYPE) {

                    valid_packets++;
                    // 如果通过Wi-Fi sniffer检测到无人机信号，设置标志并更新时间
                    drone_detected_flag = true;
                    last_drone_detection_tick = xTaskGetTickCount();
                    ESP_LOGI(MAIN_TAG, "Drone detected via Wi-Fi Sniffer! Setting flag.");

                    // Create root JSON object for this Wi-Fi detection
                    cJSON *root = cJSON_CreateObject();
                    if (root == NULL) {
                        ESP_LOGE(MAIN_TAG, "Failed to create cJSON root for Wi-Fi data.");
                        goto cleanup_wifi_json;
                    }

                    cJSON_AddStringToObject(root, "source", "WIFI_DRONE");
                    cJSON_AddNumberToObject(root, "channel", item.rx_ctrl.channel);
                    cJSON_AddNumberToObject(root, "rssi_dbm", item.rx_ctrl.rssi);

                    // Extract SSID
                    char ssid[33] = {0};
                    int ssid_pos = 36;
                    while (ssid_pos + 2 < len) {
                        uint8_t ssid_eid = p[ssid_pos];
                        uint8_t ssid_elen = p[ssid_pos + 1];
                        if (ssid_pos + 2 + ssid_elen > len) break;
                        if (ssid_eid == 0x00) { // SSID Element ID is 0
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
                    uint8_t msg_size = data[6]; // Expected 25 bytes per message block
                    uint8_t msg_count = data[7]; // Number of message blocks

                    cJSON_AddNumberToObject(root, "message_counter", counter);
                    cJSON_AddNumberToObject(root, "total_messages", msg_count);

                    if (msg_size != 25) {
                        ESP_LOGW(MAIN_TAG, "Warning: Non-standard message size %d for DJI Remote ID IE.", msg_size);
                        cJSON_AddStringToObject(root, "warning", "Non-standard message size");
                        // Decide if you want to skip processing blocks or try anyway
                        goto cleanup_wifi_json;
                    }

                    if (elen < 8 + msg_size * msg_count) {
                        ESP_LOGW(MAIN_TAG, "Warning: IE too short for %d messages. Expected %d bytes, got %d.",
                                 msg_count, 8 + msg_size * msg_count, elen);
                        cJSON_AddStringToObject(root, "warning", "IE too short for messages");
                        goto cleanup_wifi_json;
                    }

                    cJSON *blocks_array = cJSON_CreateArray();
                    if (blocks_array == NULL) {
                        ESP_LOGE(MAIN_TAG, "Failed to create cJSON array for blocks.");
                        goto cleanup_wifi_json;
                    }
                    cJSON_AddItemToObject(root, "message_blocks", blocks_array);

                    // Parse each 25-byte message block
                    const uint8_t *block_data = data + 8; // Start of the first message block
                    for (int i = 0; i < msg_count; i++) {
                        uint8_t header = block_data[0];
                        uint8_t msg_type = (header >> 4) & 0x0F;

                        switch (msg_type) {
                            case 0:   // Basic ID
                                parse_basic_id_and_add_json(blocks_array, block_data);
                                break;
                            case 1:   // Location/Vector
                                parse_location_and_add_json(blocks_array, block_data);
                                break;
                            case 4:   // System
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
                    if (json_string == NULL) {
                        ESP_LOGE(MAIN_TAG, "Failed to print cJSON object for Wi-Fi data.");
                        goto cleanup_wifi_json;
                    }

                    // Print to console
                    ESP_LOGI(MAIN_TAG, "==================== WIFI_DRONE: UAV Remote ID Detected ====================");
                    ESP_LOGI(MAIN_TAG, "JSON Output: %s", json_string);
                    ESP_LOGI(MAIN_TAG, "============================================================================");

                    // Forward the JSON string over UART1
                    uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
                    uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // Add a newline for separation

                    free(json_string); // Free the string allocated by cJSON_PrintUnformatted

                cleanup_wifi_json:
                    if (root != NULL) {
                        cJSON_Delete(root); // Free the cJSON object and all its children
                    }
                    break; // Processed one DJI IE, move to next Wi-Fi packet
                }
            }
            pos += 2 + elen; // Move to the next IE
        }

        // Print statistics every 10 seconds
        TickType_t now = xTaskGetTickCount();
        if (now - stats_timer >= pdMS_TO_TICKS(10000)) {
            ESP_LOGI(MAIN_TAG, "Stats: %lu total, %lu Remote ID packets in 10s",
                     (unsigned long)total_packets, (unsigned long)valid_packets);
            total_packets = valid_packets = 0;
            stats_timer = now;
        }
    }
}

// --- Combined Alert Control Task ---
// 蜂鸣器、震动马达和RGB LED控制任务
static void alert_control_task(void *arg) {
    // 警报将持续鸣叫/闪烁/震动，直到 DETECTION_TIMEOUT_MS 毫秒内没有新的检测
    const TickType_t DETECTION_TIMEOUT_MS = pdMS_TO_TICKS(3000); // 检测到无人机信号的超时时间

    bool current_led_is_red = true; // 用于RGB LED交替显示
    TickType_t last_alert_toggle_tick = xTaskGetTickCount(); // 用于控制RGB LED和震动马达的闪烁/震动周期
    TickType_t last_buzzer_toggle_tick = xTaskGetTickCount(); // 用于控制蜂鸣器的“滴滴滴”周期
    bool buzzer_is_on = false; // 跟踪蜂鸣器当前状态

    for (;;) {
        TickType_t current_tick = xTaskGetTickCount();

        // 只有在开机状态下才进行无人机检测和警报
        if (current_power_state == POWER_ON) {
            // 如果检测到无人机信号的标志为true，并且在设定的超时时间内有新的检测
            if (drone_detected_flag && (current_tick - last_drone_detection_tick) < DETECTION_TIMEOUT_MS) {
                // 蜂鸣器“滴滴滴”控制
                if (buzzer_is_on) {
                    if ((current_tick - last_buzzer_toggle_tick) >= BUZZER_ON_DURATION_MS) {
                        buzzer_off();
                        buzzer_is_on = false;
                        last_buzzer_toggle_tick = current_tick;
                        ESP_LOGD(MAIN_TAG, "Alert: Buzzer OFF (wait for next 'di')");
                    }
                } else { // Buzzer is off
                    if ((current_tick - last_buzzer_toggle_tick) >= BUZZER_OFF_DURATION_MS) {
                        buzzer_on();
                        buzzer_is_on = true;
                        last_buzzer_toggle_tick = current_tick;
                        ESP_LOGD(MAIN_TAG, "Alert: Buzzer ON ('di')");
                    }
                }

                // RGB LED和震动马达交替控制 (与蜂鸣器周期独立)
                if ((current_tick - last_alert_toggle_tick) >= pdMS_TO_TICKS(500)) { // 每500ms切换一次颜色和震动状态
                    if (current_led_is_red) {
                        set_led_color(255, 0, 0); // 红色
                        vibration_motor_on();
                        ESP_LOGD(MAIN_TAG, "Alert: Red LED, Vibration ON");
                    } else {
                        set_led_color(0, 0, 255); // 蓝色
                        vibration_motor_off();
                        ESP_LOGD(MAIN_TAG, "Alert: Blue LED, Vibration OFF");
                    }
                    current_led_is_red = !current_led_is_red;
                    last_alert_toggle_tick = current_tick;
                }
                vTaskDelay(pdMS_TO_TICKS(10)); // 短暂延时，以便其他任务运行
            } else {
                // 如果没有检测到无人机信号，或者已经超过了超时时间
                buzzer_off(); // 确保蜂鸣器关闭
                buzzer_is_on = false; // 重置蜂鸣器状态
                clear_led(); // 确保RGB LED关闭
                vibration_motor_off(); // 确保震动电机关闭
                
                if (drone_detected_flag) { // 仅在状态从检测到变为未检测到时打印
                    ESP_LOGI(MAIN_TAG, "Drone detection timed out. Turning off alerts.");
                    drone_detected_flag = false; // 重置标志，等待下一次检测
                }
                vTaskDelay(pdMS_TO_TICKS(100)); // 短暂延时，避免空转占用CPU
            }
        } else {
            // 如果处于关机状态，确保所有警报设备都关闭
            buzzer_off();
            buzzer_is_on = false;
            clear_led();
            vibration_motor_off();
            vTaskDelay(pdMS_TO_TICKS(500)); // 关机状态下可以更长的延时
        }
    }
}


// --- UART Initialization ---
void init_uarts(void) {
    // uart_config_t uart2_config = {
    //     .baud_rate = UART_BAUD_RATE,
    //     .data_bits = UART_DATA_8_BITS,
    //     .parity = UART_PARITY_DISABLE,
    //     .stop_bits = UART_STOP_BITS_1,
    //     .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    //     .source_clk = UART_SCLK_DEFAULT,
    // };
    // ESP_ERROR_CHECK(uart_driver_install(UART2_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart2_queue, 0));
    // ESP_ERROR_CHECK(uart_param_config(UART2_NUM, &uart2_config));
    // ESP_ERROR_CHECK(uart_set_pin(UART2_NUM, UART_PIN_NO_CHANGE, UART2_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    // ESP_LOGI(MAIN_TAG, "UART2 driver installed for RX on GPIO%d", UART2_RX_PIN);

    uart_config_t forward_uart_config = {
        .baud_rate = UART1_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(FORWARD_UART_NUM, UART_BUF_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(FORWARD_UART_NUM, &forward_uart_config));
    ESP_ERROR_CHECK(uart_set_pin(FORWARD_UART_NUM, FORWARD_UART_TX_PIN, FORWARD_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(MAIN_TAG, "Forwarding UART%d driver installed for TX on GPIO%d", FORWARD_UART_NUM, FORWARD_UART_TX_PIN);
}

// --- Power Control Functions ---

// 中断服务程序
static void IRAM_ATTR gpio_isr_handler(void* arg) {
    uint32_t gpio_num = (uint32_t) arg;
    // 尝试发送到队列，如果队列满，则丢弃（ISR中不应阻塞）
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR(); // 如果有更高优先级的任务被唤醒，进行上下文切换
    }
}

// 长按定时器回调函数
static void long_press_timer_cb(void* arg) {
    // 再次检查按键状态，确保在定时器到期时按键仍然被按下
    if (gpio_get_level(KEY_BAT_GPIO) == 0 && key_bat_pressed) {
        ESP_LOGI(POWER_TAG, "Key_BAT long pressed!");

        if (current_power_state == POWER_OFF) {
            // 从关机状态开机
            ESP_LOGI(POWER_TAG, "Turning on power...");
            gpio_set_level(BAT_CONTROL_GPIO, 0); // 拉低BAT_CONTROL实现开机
            current_power_state = POWER_ON;
        } else {
            // 从开机状态关机
            ESP_LOGI(POWER_TAG, "Turning off power...");
            gpio_set_level(BAT_CONTROL_GPIO, 1); // 拉高BAT_CONTROL实现关机
            current_power_state = POWER_OFF;
            // 在这里可以考虑添加延时或系统休眠，以确保所有任务都能在断电前停止
            // 例如：vTaskDelay(pdMS_TO_TICKS(100)); esp_deep_sleep_start();
            // 但如果 BAT_CONTROL_GPIO 直接切断电源，则无需额外休眠
        }
        key_bat_pressed = false; // 重置按键状态，防止重复触发
    } else {
        // 如果是短按或长按未达到阈值就释放了，则取消操作
        ESP_LOGI(POWER_TAG, "Key_BAT short press or released before long press detected.");
        key_bat_pressed = false; // 重置按键状态
    }
}

// GPIO事件处理任务
static void gpio_task_example(void* arg) {
    uint32_t io_num;
    for (;;) {
        // 等待GPIO事件
        if (xQueueReceive(gpio_evt_queue, &io_num, portMAX_DELAY)) {
            ESP_LOGI(POWER_TAG, "GPIO[%" PRIu32 "] intr, val: %d", io_num, gpio_get_level(io_num));

            if (io_num == KEY_BAT_GPIO) {
                int level = gpio_get_level(io_num);
                if (level == 0) { // 按键按下 (低电平)
                    if (!key_bat_pressed) { // 避免重复启动定时器
                        key_bat_pressed = true;
                        // 启动长按定时器，将毫秒转换为微秒
                        esp_timer_start_once(long_press_timer, LONG_PRESS_THRESHOLD_MS * 1000);
                        ESP_LOGI(POWER_TAG, "Key_BAT pressed, starting long press timer.");
                    }
                } else { // 按键释放 (高电平)
                    if (key_bat_pressed) { // 只有在按键被标记为按下状态时才处理释放
                        // 如果在定时器到期前释放了，则停止定时器并取消长按检测
                        esp_timer_stop(long_press_timer);
                        ESP_LOGI(POWER_TAG, "Key_BAT released, stopping long press timer.");
                        key_bat_pressed = false; // 重置按键状态

                        // 这里可以处理短按逻辑，如果需要的话
                        if (current_power_state == POWER_ON) {
                            ESP_LOGI(POWER_TAG, "Short press detected while on, doing nothing or other action.");
                            // 例如：短按可以显示电量等信息，而不是关机
                        }
                    }
                }
            }
        }
    }
}

// --- 修复后的电源控制初始化代码 ---
void init_power_control(void) {
    ESP_LOGI(POWER_TAG, "Initializing power control...");
    
    // 1. 配置按键GPIO（KEY_BAT_GPIO = GPIO6）为输入模式
    gpio_config_t key_config = {};
    key_config.intr_type = GPIO_INTR_ANYEDGE;        // 上升沿和下降沿都触发中断
    key_config.mode = GPIO_MODE_INPUT;               // 输入模式
    key_config.pin_bit_mask = (1ULL << KEY_BAT_GPIO); // 使用正确的按键GPIO
    key_config.pull_up_en = GPIO_PULLUP_ENABLE;      // 启用内部上拉
    key_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&key_config);
    
    // 2. 配置电源控制GPIO（BAT_CONTROL_GPIO = GPIO7）为输出模式
    gpio_config_t power_config = {};
    power_config.intr_type = GPIO_INTR_DISABLE;
    power_config.mode = GPIO_MODE_OUTPUT;              // 输出模式
    power_config.pin_bit_mask = (1ULL << BAT_CONTROL_GPIO); // 使用正确的电源控制GPIO
    power_config.pull_up_en = GPIO_PULLUP_DISABLE;
    power_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&power_config);
    
    // 3. 立即进行电源自锁（保持开机状态）
    gpio_set_level(BAT_CONTROL_GPIO, 1);  // 拉低实现电源自锁
    current_power_state = POWER_ON;
    ESP_LOGI(POWER_TAG, "Power self-latching enabled, system ON");
    
    // 4. 创建GPIO事件队列
    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    if (gpio_evt_queue == NULL) {
        ESP_LOGE(POWER_TAG, "Failed to create gpio_evt_queue");
        return;
    }
    // 启动GPIO事件处理任务
    xTaskCreate(gpio_task_example, "gpio_task_example", 4096, NULL, 10, NULL); // 增加任务栈大小

    // 5. 创建长按定时器
    esp_timer_create_args_t timer_args = {
        .callback = &long_press_timer_cb,
        .name = "long_press_timer"
    };
    esp_timer_create(&timer_args, &long_press_timer);
    
    // 6. 安装GPIO中断服务
    gpio_install_isr_service(0);
    gpio_isr_handler_add(KEY_BAT_GPIO, gpio_isr_handler, (void*) KEY_BAT_GPIO);
    
    ESP_LOGI(POWER_TAG, "Power control initialized successfully");
}

// --- Main Application ---
void app_main(void) {
    ESP_LOGI(MAIN_TAG, "ESP32-S3 Drone Detection Combo Application Starting...");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // --- Initialize Power Control GPIOs and Timer ---
    // --- 使用修复后的电源控制初始化函数 ---
        init_power_control();
        // Initialize UARTs
        init_uarts();

        // Initialize Wi-Fi
        wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
        ESP_ERROR_CHECK(esp_wifi_init(&cfg));
        ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL));
        ESP_ERROR_CHECK(esp_wifi_start());

        // Create Wi-Fi packet queue
        pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
        if (!pkt_queue) {
            ESP_LOGE(MAIN_TAG, "Failed to create packet queue for Wi-Fi sniffer");
            return; // Fatal error
        }

        // Set promiscuous mode for Wi-Fi
        ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
        ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));

        wifi_promiscuous_filter_t filter = {
            .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT // Only capture management frames (where beacons reside)
        };
        ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

        // Initialize Buzzer GPIO
        buzzer_init();
        // Initialize Vibration Motor GPIO
        vibration_motor_init();
        // Initialize RGB LED
        led_strip_handle = configure_led();
        clear_led(); // Ensure LED is off initially

    // Other tasks only need to run if the system is logically "ON"
    if (current_power_state == POWER_ON) {
        // xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 12, NULL);
        xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
        xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
        // 整合后的警报控制任务，处理蜂鸣器、震动马达和RGB LED
        xTaskCreate(alert_control_task, "alert_control_task", 4096, NULL, 6, NULL);
    } else {
        ESP_LOGI(MAIN_TAG, "System is OFF, not creating drone detection and alert tasks.");
        // 如果系统初始是关机状态，alert_control_task 也会被创建，
        // 但它内部会检查 current_power_state，并保持警报设备关闭
        // 也可以选择不创建这些任务，但为了简化逻辑，让它们运行并检查状态更方便
        xTaskCreate(alert_control_task, "alert_control_task", 4096, NULL, 6, NULL);
    }

    // app_main 的主循环可以移除，FreeRTOS 会调度任务
    // 也可以保留一个简单的延时，防止app_main退出
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        // ESP_LOGI(MAIN_TAG, "Main loop running, power state: %s", current_power_state == POWER_ON ? "ON" : "OFF");
    }
}