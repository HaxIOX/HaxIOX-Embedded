#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "protocol_examples_common.h"
#include "string.h"
#ifdef CONFIG_EXAMPLE_USE_CERT_BUNDLE
#include "esp_crt_bundle.h"
#endif

#include "nvs.h"
#include "nvs_flash.h"
#include "protocol_examples_common.h"
#include <sys/socket.h>
#if CONFIG_EXAMPLE_CONNECT_WIFI
#include "esp_wifi.h"
#endif

// Add these includes for your drone detection logic if they are not already there
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/queue.h"
#include "cJSON.h" // For JSON parsing

// --- OTA Specific Definitions ---
#define HASH_LEN 32
#define OTA_URL_SIZE 256
static const char *TAG_OTA = "simple_ota_example"; // Changed TAG to avoid conflict
extern const uint8_t server_cert_pem_start[] asm("_binary_ca_cert_pem_start");
extern const uint8_t server_cert_pem_end[] asm("_binary_ca_cert_pem_end");

// NVS key for OTA status/version
#define NVS_NAMESPACE "storage"
#define NVS_KEY_OTA_STATUS "ota_status" // Use this to track if OTA was recently successful

// --- Common TAG (from your original code) ---
static const char *TAG_MAIN = "DRONE_DETECTOR_COMBO"; // Changed TAG to avoid conflict

// --- UART Configuration (from your original code) ---
#define UART2_NUM UART_NUM_2
#define UART2_TX_PIN (GPIO_NUM_15)
#define UART2_RX_PIN (GPIO_NUM_16)
#define FORWARD_UART_NUM UART_NUM_1
#define FORWARD_UART_TX_PIN (GPIO_NUM_17)
#define FORWARD_UART_RX_PIN (GPIO_NUM_18)
#define UART_BAUD_RATE 115200
#define UART1_BAUD_RATE 9600
#define UART_BUF_SIZE (1024)
#define LINE_BUF_SIZE (128)

// --- Buzzer Configuration (from your original code) ---
#define BUZZER_GPIO GPIO_NUM_4
#define BUZZER_ON_DURATION_MS pdMS_TO_TICKS(200)
#define BUZZER_OFF_DURATION_MS pdMS_TO_TICKS(800)

// --- Global Flag for Drone Detection (from your original code) ---
static volatile bool drone_detected_flag = false;
static TickType_t last_drone_detection_tick = 0;

// --- DJI Model Identification (from your original code) ---
typedef struct {
    const char *prefix;
    const char *model_name;
} dji_prefix_to_model_t;

static const dji_prefix_to_model_t dji_prefix_map[] = {
    {"1Z", "Matrice 300 RTK"}, {"3H", "Matrice 300 RTK"},
    {"M6", "Matrice 600 Series"}, {"M8", "Matrice 600 Series"},
    {"05", "AGRAS MG-1 Series"}, {"08", "AGRAS MG-1 Series"}, {"0C", "AGRAS MG-1 Series"},
    {"0D", "AGRAS MG-1 Series"}, {"0Y", "AGRAS MG-1 Series"}, {"DA", "AGRAS MG-1 Series"},
    {"DI", "AGRAS MG-1 Series"}, {"12", "AGRAS MG-1 Series"}, {"14", "AGRAS MG-1 Series"},
    {"17", "AGRAS MG-1 Series"},
    {"45", "AGRAS T10"}, {"3T", "AGRAS T10"}, {"3U", "AGRAS T10"}, {"4V", "AGRAS T10"},
    {"15", "Avata"},
    {"37", "FPV/Goggles"}, {"0D", "FPV/Goggles"}, {"0F", "FPV/Goggles"},
    {"FH", "Inspire 1 Series"}, {"W1", "Inspire 1 Series"}, {"W2", "Inspire 1 Series"},
    {"03", "Inspire 1 Series"}, {"04", "Inspire 1 Series"},
    {"EB", "Inspire 2"}, {"EH", "Inspire 2"}, {"FA", "Inspire 2"}, {"FB", "Inspire 2"},
    {"FC", "Inspire 2"}, {"HI", "Inspire 2"}, {"IA", "Inspire 2"}, {"09", "Inspire 2"},
    {"0A", "Inspire 2"}, {"0D", "Inspire 2"},
    {"15", "Inspire 3"},
    {"DK", "Matrice 100"}, {"ED", "Matrice 100"}, {"EK", "Matrice 100"},
    {"FJ", "Matrice 100"}, {"M0", "Matrice 100"}, {"P0", "Matrice 100"},
    {"04", "Matrice 100"},
    {"1D", "Matrice 200/210 Series"}, {"1G", "Matrice 200/210 Series"},
    {"FI", "Matrice 200/210 Series"}, {"GF", "Matrice 200/210 Series"},
    {"09", "Matrice 200/210 Series"}, {"0F", "Matrice 200/210 Series"},
    {"0G", "Matrice 200/210 Series"}, {"0N", "Matrice 200/210 Series"},
    {"17", "Matrice 200/210 Series"},
    {"15", "Matrice 30"},
    {"0K", "Mavic 2 Series"}, {"0M", "Mavic 2 Series"}, {"0P", "Mavic 2 Series"},
    {"12", "Mavic 2 Series"}, {"13", "Mavic 2 Series"}, {"16", "Mavic 2 Series"},
    {"1A", "Mavic 2 Series"}, {"27", "Mavic 2 Series"}, {"29", "Mavic 2 Series"},
    {"4G", "Mavic 2 Series"}, {"FJ", "Mavic 2 Series"}, {"FK", "Mavic 2 Series"},
    {"GD", "Mavic 2 Series"}, {"IA", "Mavic 2 Series"}, {"ID", "Mavic 2 Series"},
    {"SM", "Mavic 2 Series"}, {"YC", "Mavic 2 Series"},
    {"15", "Mavic 3/3 Cine/3E/3T"}, {"45", "Mavic 3/3 Cine/3E/3T"},
    {"4E", "Mavic 3/3 Cine/3E/3T"}, {"56", "Mavic 3/3 Cine/3E/3T"},
    {"0K", "Mavic Air Series"}, {"15", "Mavic Air Series"}, {"1W", "Mavic Air Series"},
    {"3N", "Mavic Air Series"}, {"3Y", "Mavic Air Series"},
    {"1S", "Mavic Mini/ Mini 2 Series"}, {"1T", "Mavic Mini/ Mini 2 Series"},
    {"1U", "Mavic Mini/ Mini 2 Series"}, {"1W", "Mavic Mini/ Mini 2 Series"},
    {"37", "Mavic Mini/ Mini 2 Series"}, {"39", "Mavic Mini/ Mini 2 Series"},
    {"48", "Mavic Mini/ Mini 2 Series"}, {"3N", "Mavic Mini/ Mini 2 Series"},
    {"3Q", "Mavic Mini/ Mini 2 Series"}, {"5D", "Mavic Mini/ Mini 2 Series"},
    {"5F", "Mavic Mini/ Mini 2 Series"}, {"HH", "Mavic Mini/ Mini 2 Series"},
    {"HI", "Mavic Mini/ Mini 2 Series"}, {"HK", "Mavic Mini/ Mini 2 Series"},
    {"JF", "Mavic Mini/ Mini 2 Series"}, {"JH", "Mavic Mini/ Mini 2 Series"},
    {"YC", "Mavic Mini/ Mini 2 Series"},
    {"08", "Mavic Pro/Pro Platinum"}, {"09", "Mavic Pro/Pro Platinum"},
    {"1S", "Mini SE"}, {"1T", "Mini SE"}, {"3Q", "Mini SE"}, {"3T", "Mini SE"},
    {"4A", "Mini SE"}, {"4C", "Mini SE"}, {"4D", "Mini SE"}, {"4G", "Mini SE"},
    {"YC", "Mini SE"},
    {"6C", "Mini 2 SE"},
    {"07", "Phantom 2"},
    {"0J", "Phantom 3 All Series"}, {"GA", "Phantom 3 All Series"}, {"GB", "Phantom 3 All Series"},
    {"HG", "Phantom 3 All Series"}, {"P5", "Phantom 3 All Series"}, {"P7", "Phantom 3 All Series"},
    {"03", "Phantom 3 All Series"}, {"06", "Phantom 3 All Series"}, {"07", "Phantom 3 All Series"},
    {"08", "Phantom 3 All Series"},
    {"0U", "Phantom 4 All Series"}, {"0V", "Phantom 4 All Series"}, {"0Y", "Phantom 4 All Series"},
    {"0Z", "Phantom 4 All Series"}, {"11", "Phantom 4 All Series"}, {"18", "Phantom 4 All Series"},
    {"1U", "Phantom 4 All Series"}, {"37", "Phantom 4 All Series"}, {"04", "Phantom 4 All Series"},
    {"07", "Phantom 4 All Series"}, {"08", "Phantom 4 All Series"}, {"0A", "Phantom 4 All Series"},
    {"0B", "Phantom 4 All Series"}, {"0D", "Phantom 4 All Series"}, {"0H", "Phantom 4 All Series"},
    {"0A", "Spark"}, {"0B", "Spark"}, {"0C", "Spark"},
    {"0T", "Tello"},
    {"0Q", "Wind Series"}, {"20", "Wind Series"}, {"06", "Wind Series"},
    {"895", "DJI Air 3S"},
};

const char* identify_dji_model(const char *sn_in) {
    if (sn_in == NULL || strlen(sn_in) == 0) {
        return "未知机型";
    }
    char sn_work[40] = {0};
    strncpy(sn_work, sn_in, sizeof(sn_work) - 1);
    for (int i = 0; sn_work[i]; i++) {
        sn_work[i] = toupper((unsigned char)sn_work[i]);
    }
    char *core = sn_work;
    if (strncmp(core, "1581F", 5) == 0) {
        core = core + 5;
        int core_len = strlen(core);
        if (core_len > 0 && core[core_len - 1] == '0') {
            core[core_len - 1] = '\0';
        }
    }
    int map_size = sizeof(dji_prefix_map) / sizeof(dji_prefix_to_model_t);
    for (int i = 0; i < map_size; i++) {
        const char *pfx = dji_prefix_map[i].prefix;
        if (strncmp(core, pfx, strlen(pfx)) == 0) {
            return dji_prefix_map[i].model_name;
        }
    }
    return "未知机型";
}

// --- Drone Detection Board Data Parsing (from your original code) ---
typedef struct {
    uint8_t type_code;
    const char* description;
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
    {0x00, "Unidentified"}
};

const char* get_drone_description(uint8_t type_code) {
    for (size_t i = 0; i < sizeof(drone_type_mappings) / sizeof(drone_type_mappings[0]); ++i) {
        if (drone_type_mappings[i].type_code == type_code) {
            return drone_type_mappings[i].description;
        }
    }
    return "Unknown Type";
}

// --- Buzzer Control Functions (from your original code) ---
void buzzer_init(void) {
    gpio_reset_pin(BUZZER_GPIO);
    gpio_set_direction(BUZZER_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_GPIO, 0);
    ESP_LOGI(TAG_MAIN, "Buzzer GPIO%d initialized.", BUZZER_GPIO);
}

void buzzer_on(void) {
    gpio_set_level(BUZZER_GPIO, 1);
}

void buzzer_off(void) {
    gpio_set_level(BUZZER_GPIO, 0);
}

// --- UART Data Processing and Forwarding (from your original code) ---
static QueueHandle_t uart2_queue;
static char uart2_line_buffer[LINE_BUF_SIZE];
static int uart2_line_buffer_idx = 0;

static void process_and_forward_uart_data(const char *data_line) {
    ESP_LOGD(TAG_MAIN, "Raw data from UART2: [%s]", data_line);

    if (strlen(data_line) < 15 || data_line[0] != 'F' || data_line[5] != 'R' || data_line[9] != 'T' || data_line[12] != 'C') {
        ESP_LOGW(TAG_MAIN, "Invalid UART2 data format: %s", data_line);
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

    const char* type_desc = get_drone_description(type_code);

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        ESP_LOGE(TAG_MAIN, "Failed to create cJSON object for UART data.");
        return;
    }

    cJSON_AddStringToObject(root, "source", "UART_DRONE");
    cJSON_AddNumberToObject(root, "freq_mhz", freq);
    cJSON_AddNumberToObject(root, "rssi", rssi);
    cJSON_AddStringToObject(root, "type_hex", type_str);
    cJSON_AddStringToObject(root, "type_desc", type_desc);
    cJSON_AddStringToObject(root, "raw_c", c_val_str);

    char *json_string = cJSON_PrintUnformatted(root);
    if (json_string == NULL) {
        ESP_LOGE(TAG_MAIN, "Failed to print cJSON object for UART data.");
        cJSON_Delete(root);
        return;
    }

    ESP_LOGI(TAG_MAIN, "Processed UART Data (JSON): %s", json_string);
    uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
    uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2);

    if (freq > 0 || rssi != 0 || type_code != 0x00) {
        drone_detected_flag = true;
        last_drone_detection_tick = xTaskGetTickCount();
        ESP_LOGI(TAG_MAIN, "Drone detected via UART! Setting flag.");
    }

    cJSON_Delete(root);
    free(json_string);
}

static void uart2_rx_task(void *arg) {
    uart_event_t event;
    uint8_t *data_tmp = (uint8_t *)malloc(UART_BUF_SIZE);
    if (data_tmp == NULL) {
        ESP_LOGE(TAG_MAIN, "Failed to allocate memory for UART data buffer");
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG_MAIN, "UART2 RX task started.");
    for (;;) {
        if (xQueueReceive(uart2_queue, (void *)&event, (TickType_t)portMAX_DELAY)) {
            switch (event.type) {
            case UART_DATA:
                {
                    int len = uart_read_bytes(UART2_NUM, data_tmp, event.size, portMAX_DELAY);
                    if (len > 0) {
                        for (int i = 0; i < len; i++) {
                            if (data_tmp[i] == '\n' && uart2_line_buffer_idx > 0 && uart2_line_buffer[uart2_line_buffer_idx - 1] == '\r') {
                                uart2_line_buffer[uart2_line_buffer_idx - 1] = '\0';
                                process_and_forward_uart_data(uart2_line_buffer);
                                uart2_line_buffer_idx = 0;
                            } else if (uart2_line_buffer_idx < LINE_BUF_SIZE - 1) {
                                uart2_line_buffer[uart2_line_buffer_idx++] = data_tmp[i];
                            } else {
                                ESP_LOGW(TAG_MAIN, "Line buffer overflow, discarding line from UART2.");
                                uart2_line_buffer_idx = 0;
                            }
                        }
                    }
                }
                break;
            case UART_FIFO_OVF:
                ESP_LOGW(TAG_MAIN, "UART2 HW FIFO overflow");
                uart_flush_input(UART2_NUM);
                xQueueReset(uart2_queue);
                uart2_line_buffer_idx = 0;
                break;
            case UART_BUFFER_FULL:
                ESP_LOGW(TAG_MAIN, "UART2 Ring Buffer full");
                uart_flush_input(UART2_NUM);
                xQueueReset(uart2_queue);
                uart2_line_buffer_idx = 0;
                break;
            default:
                ESP_LOGW(TAG_MAIN, "Unhandled UART2 event type: %d", event.type);
                uart2_line_buffer_idx = 0;
                break;
            }
        }
    }
    free(data_tmp);
    vTaskDelete(NULL);
}

// --- WiFi Sniffer Configuration (from your original code) ---
static QueueHandle_t pkt_queue;
#define MAX_PKT_SIZE 512
#define DJI_OUI_0 0xFA
#define DJI_OUI_1 0x0B
#define DJI_OUI_2 0xBC
#define DJI_VENDOR_TYPE 0x0D

typedef struct {
    uint16_t len;
    wifi_pkt_rx_ctrl_t rx_ctrl;
    uint8_t payload[MAX_PKT_SIZE];
} pkt_item_t;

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
        pkt_item_t dummy;
        xQueueReceiveFromISR(pkt_queue, &dummy, NULL);
        xQueueSendFromISR(pkt_queue, &item, &woke);
    }
    if (woke) portYIELD_FROM_ISR();
}

static void channel_hop_task(void *pv) {
    const int chs[] = {1, 6, 11};
    int idx = 0;
    while (1) {
        esp_wifi_set_channel(chs[idx], WIFI_SECOND_CHAN_NONE);
        vTaskDelay(pdMS_TO_TICKS(400));
        idx = (idx + 1) % 3;
    }
}

static void add_json_block_common(cJSON *parent_array, const uint8_t *data, const char *block_name, uint8_t msg_type, uint8_t version) {
    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;
    cJSON_AddStringToObject(block_obj, "block_type", block_name);
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddItemToArray(parent_array, block_obj);
}

static void parse_basic_id_and_add_json(cJSON *blocks_array, const uint8_t *data) {
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;

    uint8_t id_ua_type = data[1];
    uint8_t id_type = (id_ua_type >> 4) & 0x0F;
    uint8_t ua_type = id_ua_type & 0x0F;

    char uas_id[21] = {0};
    memcpy(uas_id, data + 2, 20);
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

    if (strlen(uas_id) > 0) {
        const char* model_name = identify_dji_model(uas_id);
        const char* brand_name = "未知品牌";
        if (strcmp(model_name, "未知机型") != 0 || strncmp(uas_id, "1581", 4) == 0) {
             brand_name = "大疆 (DJI)";
        }
        cJSON_AddStringToObject(block_obj, "drone_brand", brand_name);
        cJSON_AddStringToObject(block_obj, "drone_model", model_name);
    } else {
        cJSON_AddStringToObject(block_obj, "drone_brand", "未知品牌");
        cJSON_AddStringToObject(block_obj, "drone_model", "未知机型");
    }
    cJSON_AddItemToArray(blocks_array, block_obj);
}

static void parse_location_and_add_json(cJSON *blocks_array, const uint8_t *data) {
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;

    uint8_t status_byte = data[1];
    uint8_t op_status = (status_byte >> 4) & 0x0F;
    bool height_type_agl = (status_byte & 0x04) != 0;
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

    float speed_factor = speed_mult ? 0.75f : 0.25f;
    float vert_speed_factor = 0.5f;
    float alt_factor = 0.5f;
    float coord_factor = 10000000.0;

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
    float alt_factor = 0.5f;
    float coord_factor = 10000000.0;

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

static void parse_unknown_block_and_add_json(cJSON *blocks_array, const uint8_t *data, uint8_t msg_type) {
    char hex_str[76] = {0};
    for (int i = 0; i < 25; i++) {
        sprintf(hex_str + i*3, "%02X ", data[i]);
    }
    hex_str[75] = '\0';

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

        if (len < 36 || (p[0] & 0xFC) != 0x80) {
            continue;
        }

        int pos = 36;

        while (pos + 2 < len) {
            uint8_t eid = p[pos];
            uint8_t elen = p[pos + 1];

            if (pos + 2 + elen > len) break;

            if (eid == 0xDD && elen >= 7) {
                const uint8_t *data = p + pos + 2;

                if (data[0] == DJI_OUI_0 && data[1] == DJI_OUI_1 &&
                    data[2] == DJI_OUI_2 && data[3] == DJI_VENDOR_TYPE) {

                    valid_packets++;
                    drone_detected_flag = true;
                    last_drone_detection_tick = xTaskGetTickCount();
                    ESP_LOGI(TAG_MAIN, "Drone detected via Wi-Fi Sniffer! Setting flag.");

                    cJSON *root = cJSON_CreateObject();
                    if (root == NULL) {
                        ESP_LOGE(TAG_MAIN, "Failed to create cJSON root for Wi-Fi data.");
                        goto cleanup_wifi_json;
                    }

                    cJSON_AddStringToObject(root, "source", "WIFI_DRONE");
                    cJSON_AddNumberToObject(root, "channel", item.rx_ctrl.channel);
                    cJSON_AddNumberToObject(root, "rssi_dbm", item.rx_ctrl.rssi);

                    char ssid[33] = {0};
                    int ssid_pos = 36;
                    while (ssid_pos + 2 < len) {
                        if (p[ssid_pos] == 0x00) { // SSID Element ID
                            uint8_t ssid_len = p[ssid_pos + 1];
                            if (ssid_len > 0 && ssid_len <= 32) {
                                memcpy(ssid, p + ssid_pos + 2, ssid_len);
                                ssid[ssid_len] = '\0';
                            }
                            break;
                        }
                        ssid_pos += p[ssid_pos+1] + 2;
                    }
                    if (strlen(ssid) > 0) {
                        cJSON_AddStringToObject(root, "ssid", ssid);
                    } else {
                        cJSON_AddStringToObject(root, "ssid", "N/A");
                    }

                    cJSON *blocks_array = cJSON_CreateArray();
                    if (blocks_array == NULL) {
                        ESP_LOGE(TAG_MAIN, "Failed to create cJSON blocks array.");
                        cJSON_Delete(root);
                        goto cleanup_wifi_json;
                    }
                    cJSON_AddItemToObject(root, "blocks", blocks_array);

                    const uint8_t *block_data_start = data + 4; // After OUI and Type
                    int remaining_len = elen - 4;

                    while (remaining_len >= 2) { // Minimum block header is 2 bytes (msg_type, version)
                        uint8_t block_header = block_data_start[0];
                        uint8_t block_msg_type = (block_header >> 4) & 0x0F;
                        uint8_t block_version = block_header & 0x0F;

                        // All blocks in Opensky Remote ID are 25 bytes total (1 header + 24 data)
                        if (remaining_len < 25) {
                            ESP_LOGW(TAG_MAIN, "Partial block received, remaining_len: %d", remaining_len);
                            break;
                        }

                        switch (block_msg_type) {
                            case 0: // Basic ID Message
                                parse_basic_id_and_add_json(blocks_array, block_data_start);
                                break;
                            case 1: // Location/Vector Message
                                parse_location_and_add_json(blocks_array, block_data_start);
                                break;
                            case 2: // Product Information Message (Not implemented in detail in original, just common)
                                add_json_block_common(blocks_array, block_data_start, "Product Information", block_msg_type, block_version);
                                break;
                            case 3: // System Message
                                parse_system_and_add_json(blocks_array, block_data_start);
                                break;
                            case 4: // Operator Location Message (Not implemented in detail in original, just common)
                                add_json_block_common(blocks_array, block_data_start, "Operator Location", block_msg_type, block_version);
                                break;
                            case 5: // Self-ID Message (Not implemented in detail in original, just common)
                                add_json_block_common(blocks_array, block_data_start, "Self-ID", block_msg_type, block_version);
                                break;
                            case 6: // Timestamp Message (Not implemented in detail in original, just common)
                                add_json_block_common(blocks_array, block_data_start, "Timestamp", block_msg_type, block_version);
                                break;
                            default: // Unknown block type
                                parse_unknown_block_and_add_json(blocks_array, block_data_start, block_msg_type);
                                break;
                        }
                        block_data_start += 25; // Each block is 25 bytes
                        remaining_len -= 25;
                    }

                    char *json_string_wifi = cJSON_PrintUnformatted(root);
                    if (json_string_wifi == NULL) {
                        ESP_LOGE(TAG_MAIN, "Failed to print cJSON object for Wi-Fi data.");
                        cJSON_Delete(root);
                        goto cleanup_wifi_json;
                    }

                    ESP_LOGI(TAG_MAIN, "Processed Wi-Fi Data (JSON): %s", json_string_wifi);
                    uart_write_bytes(FORWARD_UART_NUM, json_string_wifi, strlen(json_string_wifi));
                    uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2);

                    free(json_string_wifi);
                    cJSON_Delete(root);

                    // Skip other IEs after finding a valid DJI IE
                    break;
                }
            }
            pos += elen + 2; // Move to the next IE
        }

        if (xTaskGetTickCount() - stats_timer >= pdMS_TO_TICKS(10000)) { // Every 10 seconds
            ESP_LOGI(TAG_MAIN, "Total packets: %lu, Valid DJI packets: %lu", total_packets, valid_packets);
            stats_timer = xTaskGetTickCount();
        }
    cleanup_wifi_json:; // Label for goto
    }
}


// --- OTA functions ---
esp_err_t _http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
    case HTTP_EVENT_ERROR:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_ERROR");
        break;
    case HTTP_EVENT_ON_CONNECTED:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_ON_CONNECTED");
        break;
    case HTTP_EVENT_HEADER_SENT:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_HEADER_SENT");
        break;
    case HTTP_EVENT_ON_HEADER:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
        break;
    case HTTP_EVENT_ON_DATA:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
        break;
    case HTTP_EVENT_ON_FINISH:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_ON_FINISH");
        break;
    case HTTP_EVENT_DISCONNECTED:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_DISCONNECTED");
        break;
    case HTTP_EVENT_REDIRECT:
        ESP_LOGD(TAG_OTA, "HTTP_EVENT_REDIRECT");
        break;
    }
    return ESP_OK;
}

void simple_ota_example_task(void *pvParameter)
{
    ESP_LOGI(TAG_OTA, "Starting OTA example task");

    // Check NVS to prevent repeated OTA updates
    nvs_handle_t nvs_handle;
    esp_err_t err_nvs = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err_nvs != ESP_OK) {
        ESP_LOGE(TAG_OTA, "Error (%s) opening NVS handle!", esp_err_to_name(err_nvs));
        vTaskDelete(NULL);
        return;
    }

    uint8_t ota_status = 0;
    esp_err_t get_err = nvs_get_u8(nvs_handle, NVS_KEY_OTA_STATUS, &ota_status);
    if (get_err == ESP_OK && ota_status == 1) {
        ESP_LOGI(TAG_OTA, "OTA was recently successful. Skipping update.");
        nvs_close(nvs_handle);
        vTaskDelete(NULL);
        return;
    } else if (get_err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG_OTA, "NVS_KEY_OTA_STATUS not found, proceeding with OTA check.");
    } else if (get_err != ESP_OK) {
        ESP_LOGE(TAG_OTA, "Error (%s) reading OTA status from NVS!", esp_err_to_name(get_err));
        nvs_close(nvs_handle);
        vTaskDelete(NULL);
        return;
    }

#ifdef CONFIG_EXAMPLE_FIRMWARE_UPGRADE_BIND_IF
    esp_netif_t *netif = get_example_netif_from_desc(bind_interface_name);
    if (netif == NULL) {
        ESP_LOGE(TAG_OTA, "Can't find netif from interface description");
        abort();
    }
    struct ifreq ifr;
    esp_netif_get_netif_impl_name(netif, ifr.ifr_name);
    ESP_LOGI(TAG_OTA, "Bind interface name is %s", ifr.ifr_name);
#endif
    esp_http_client_config_t config = {
        .url = CONFIG_EXAMPLE_FIRMWARE_UPGRADE_URL,
#ifdef CONFIG_EXAMPLE_USE_CERT_BUNDLE
        .crt_bundle_attach = esp_crt_bundle_attach,
#else
        .cert_pem = (char *)server_cert_pem_start,
#endif /* CONFIG_EXAMPLE_USE_CERT_BUNDLE */
        .event_handler = _http_event_handler,
        .keep_alive_enable = true,
#ifdef CONFIG_EXAMPLE_FIRMWARE_UPGRADE_BIND_IF
        .if_name = &ifr,
#endif
    };

#ifdef CONFIG_EXAMPLE_FIRMWARE_UPGRADE_URL_FROM_STDIN
    char url_buf[OTA_URL_SIZE];
    if (strcmp(config.url, "FROM_STDIN") == 0) {
        example_configure_stdin_stdout();
        fgets(url_buf, OTA_URL_SIZE, stdin);
        int len = strlen(url_buf);
        url_buf[len - 1] = '\0';
        config.url = url_buf;
    } else {
        ESP_LOGE(TAG_OTA, "Configuration mismatch: wrong firmware upgrade image url");
        abort();
    }
#endif

#ifdef CONFIG_EXAMPLE_SKIP_COMMON_NAME_CHECK
    config.skip_cert_common_name_check = true;
#endif

    esp_https_ota_config_t ota_config = {
        .http_config = &config,
    };
    ESP_LOGI(TAG_OTA, "Attempting to download update from %s", config.url);
    esp_err_t ret = esp_https_ota(&ota_config);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG_OTA, "OTA Succeed, Rebooting...");
        // Set NVS flag to indicate successful OTA
        err_nvs = nvs_set_u8(nvs_handle, NVS_KEY_OTA_STATUS, 1);
        if (err_nvs != ESP_OK) {
            ESP_LOGE(TAG_OTA, "Failed to write OTA status to NVS (%s)", esp_err_to_name(err_nvs));
        }
        nvs_commit(nvs_handle);
        nvs_close(nvs_handle);
        esp_restart();
    } else {
        ESP_LOGE(TAG_OTA, "Firmware upgrade failed");
        // Clear NVS flag on failure, or reset it after a period if you want to retry
        err_nvs = nvs_set_u8(nvs_handle, NVS_KEY_OTA_STATUS, 0); // Reset status
        if (err_nvs != ESP_OK) {
            ESP_LOGE(TAG_OTA, "Failed to write OTA status to NVS (%s)", esp_err_to_name(err_nvs));
        }
        nvs_commit(nvs_handle);
        nvs_close(nvs_handle);
    }
    while (1) {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

static void print_sha256(const uint8_t *image_hash, const char *label)
{
    char hash_print[HASH_LEN * 2 + 1];
    hash_print[HASH_LEN * 2] = 0;
    for (int i = 0; i < HASH_LEN; ++i) {
        sprintf(&hash_print[i * 2], "%02x", image_hash[i]);
    }
    ESP_LOGI(TAG_OTA, "%s %s", label, hash_print);
}

static void get_sha256_of_partitions(void)
{
    uint8_t sha_256[HASH_LEN] = { 0 };
    esp_partition_t partition;

    partition.address   = ESP_BOOTLOADER_OFFSET;
    partition.size      = ESP_PARTITION_TABLE_OFFSET;
    partition.type      = ESP_PARTITION_TYPE_APP;
    esp_partition_get_sha256(&partition, sha_256);
    print_sha256(sha_256, "SHA-256 for bootloader: ");

    esp_partition_get_sha256(esp_ota_get_running_partition(), sha_256);
    print_sha256(sha_256, "SHA-256 for current firmware: ");
}

// --- Main application logic task ---
void drone_detector_main_task(void *pvParameter) {
    ESP_LOGI(TAG_MAIN, "Drone detector main task started.");

    // Initialize UART2 for receiving from detection board
    uart_config_t uart2_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_driver_install(UART2_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart2_queue, 0);
    uart_param_config(UART2_NUM, &uart2_config);
    uart_set_pin(UART2_NUM, UART2_TX_PIN, UART2_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    ESP_LOGI(TAG_MAIN, "UART2 configured for detection board RX.");

    // Initialize UART1 for forwarding processed data
    uart_config_t uart1_config = {
        .baud_rate = UART1_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_driver_install(FORWARD_UART_NUM, UART_BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(FORWARD_UART_NUM, &uart1_config);
    uart_set_pin(FORWARD_UART_NUM, FORWARD_UART_TX_PIN, FORWARD_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    ESP_LOGI(TAG_MAIN, "UART1 configured for data forwarding TX.");

    // Initialize Buzzer
    buzzer_init();

    // Initialize Wi-Fi for promiscuous mode (Sniffer)
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(&sniffer_cb));

    pkt_queue = xQueueCreate(10, sizeof(pkt_item_t)); // Create packet queue for sniffer
    if (pkt_queue == NULL) {
        ESP_LOGE(TAG_MAIN, "Failed to create packet queue");
        vTaskDelete(NULL);
        return;
    }

    xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 10, NULL);
    xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 5, NULL);
    xTaskCreate(channel_hop_task, "channel_hop_task", 2048, NULL, 5, NULL);

    while (1) {
        // Drone detection logic from your original code
        if (drone_detected_flag) {
            buzzer_on();
            vTaskDelay(BUZZER_ON_DURATION_MS);
            buzzer_off();
            vTaskDelay(BUZZER_OFF_DURATION_MS);

            // Reset flag if no detection for a certain period (e.g., 5 seconds)
            if (xTaskGetTickCount() - last_drone_detection_tick > pdMS_TO_TICKS(5000)) {
                drone_detected_flag = false;
                ESP_LOGI(TAG_MAIN, "No drone detected for 5 seconds, resetting flag.");
            }
        } else {
            buzzer_off(); // Ensure buzzer is off if no drone is detected
            vTaskDelay(pdMS_TO_TICKS(100)); // Small delay to prevent busy-waiting
        }
    }
}


void app_main(void)
{
    ESP_LOGI(TAG_MAIN, "Drone detector app_main start");

    // Initialize NVS.
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    get_sha256_of_partitions();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* This helper function configures Wi-Fi or Ethernet */
    ESP_ERROR_CHECK(example_connect());

#if CONFIG_EXAMPLE_CONNECT_WIFI
    esp_wifi_set_ps(WIFI_PS_NONE);
#endif // CONFIG_EXAMPLE_CONNECT_WIFI

    // --- OTA Check and Task Creation ---
    nvs_handle_t nvs_handle;
    esp_err_t err_nvs_main = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err_nvs_main != ESP_OK) {
        ESP_LOGE(TAG_MAIN, "Error (%s) opening NVS handle from app_main!", esp_err_to_name(err_nvs_main));
        // Proceed with main application logic, but OTA might not work as expected
    } else {
        uint8_t ota_status_check = 0;
        esp_err_t get_status_err = nvs_get_u8(nvs_handle, NVS_KEY_OTA_STATUS, &ota_status_check);

        if (get_status_err == ESP_OK && ota_status_check == 1) {
            ESP_LOGI(TAG_MAIN, "Previous OTA was successful. Resetting OTA status for next check.");
            // Reset the flag to allow future updates. You might want to remove this
            // if you expect to manually trigger updates or rely on version checks.
            // For now, it allows a retry on next boot if an update is available.
            nvs_set_u8(nvs_handle, NVS_KEY_OTA_STATUS, 0);
            nvs_commit(nvs_handle);
        }
        nvs_close(nvs_handle);
    }
    // Always create the OTA task, but its internal logic will decide if an update is needed
    // Consider running this task less frequently or only when a trigger is received (e.g., MQTT, button press)
    // For this example, it runs once on boot to check for updates.
    xTaskCreate(&simple_ota_example_task, "ota_example_task", 8192, NULL, 5, NULL);


    // Start the main drone detection application logic
    xTaskCreate(&drone_detector_main_task, "drone_detector_main_task", 8192, NULL, 6, NULL);
}