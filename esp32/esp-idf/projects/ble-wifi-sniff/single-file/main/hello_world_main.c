// #include <stdio.h>
// #include <string.h>
// #include <stdlib.h> // For atoi, strtol

// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/queue.h"
// #include "driver/uart.h"
// #include "driver/gpio.h"
// #include "esp_log.h"
// #include "esp_system.h"
// #include "esp_wifi_types.h"
// #include "esp_wifi.h"
// #include "nvs_flash.h"
// #include "esp_netif.h"
// #include "esp_event.h"

// // 引入 cJSON 库
// #include "cJSON.h"

// // --- Common TAG ---
// static const char *TAG = "DRONE_DETECTOR_COMBO";

// // --- UART Configuration ---
// // UART2 for receiving from detection board
// #define UART2_NUM UART_NUM_2
// #define UART2_TX_PIN (GPIO_NUM_15) // Change this to your actual pin
// #define UART2_RX_PIN (GPIO_NUM_16) // Change this to your actual pin

// // UART1 for forwarding processed data
// #define FORWARD_UART_NUM UART_NUM_1
// #define FORWARD_UART_TX_PIN (GPIO_NUM_17) // Change this to your actual pin43,44
// #define FORWARD_UART_RX_PIN (GPIO_NUM_18) // Change this to your actual pin, or UART_PIN_NO_CHANGE if not used for RX

// #define UART_BAUD_RATE 115200
// #define UART1_BAUD_RATE 9600
// #define UART_BUF_SIZE (1024)
// #define LINE_BUF_SIZE (128)

// // --- Drone Detection Board Data Parsing ---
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

// // --- UART Data Processing and Forwarding ---
// static QueueHandle_t uart2_queue;
// static char uart2_line_buffer[LINE_BUF_SIZE];
// static int uart2_line_buffer_idx = 0;

// static void process_and_forward_uart_data(const char *data_line) {
//     ESP_LOGD(TAG, "Raw data from UART2: [%s]", data_line);

//     if (strlen(data_line) < 15 || data_line[0] != 'F' || data_line[5] != 'R' || data_line[9] != 'T' || data_line[12] != 'C') {
//         ESP_LOGW(TAG, "Invalid UART2 data format: %s", data_line);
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
//         ESP_LOGE(TAG, "Failed to create cJSON object for UART data.");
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
//         ESP_LOGE(TAG, "Failed to print cJSON object for UART data.");
//         cJSON_Delete(root);
//         return;
//     }

//     ESP_LOGI(TAG, "Processed UART Data (JSON): %s", json_string);
//     uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
//     uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // 添加换行符

//     cJSON_Delete(root); // 释放 cJSON 对象及其所有子项
//     free(json_string);  // 释放 cJSON_PrintUnformatted 分配的内存
// }

// static void uart2_rx_task(void *arg) {
//     uart_event_t event;
//     uint8_t *data_tmp = (uint8_t *)malloc(UART_BUF_SIZE);
//     if (data_tmp == NULL) {
//         ESP_LOGE(TAG, "Failed to allocate memory for UART data buffer");
//         vTaskDelete(NULL);
//         return;
//     }
//     ESP_LOGI(TAG, "UART2 RX task started.");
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
//                                 ESP_LOGW(TAG, "Line buffer overflow, discarding line from UART2.");
//                                 uart2_line_buffer_idx = 0;
//                             }
//                         }
//                     }
//                 }
//                 break;
//             case UART_FIFO_OVF:
//                 ESP_LOGW(TAG, "UART2 HW FIFO overflow");
//                 uart_flush_input(UART2_NUM);
//                 xQueueReset(uart2_queue);
//                 uart2_line_buffer_idx = 0;
//                 break;
//             case UART_BUFFER_FULL:
//                 ESP_LOGW(TAG, "UART2 Ring Buffer full");
//                 uart_flush_input(UART2_NUM);
//                 xQueueReset(uart2_queue);
//                 uart2_line_buffer_idx = 0;
//                 break;
//             default:
//                 ESP_LOGW(TAG, "Unhandled UART2 event type: %d", event.type);
//                 uart2_line_buffer_idx = 0;
//                 break;
//             }
//         }
//     }
//     free(data_tmp);
//     vTaskDelete(NULL);
// }

// // --- WiFi Sniffer Configuration ---
// static QueueHandle_t pkt_queue;

// #define MAX_PKT_SIZE 512
// // #define MIN_PRINT_INTERVAL     pdMS_TO_TICKS(100) // Not directly used with JSON output

// // DJI Vendor IE Identifier
// #define DJI_OUI_0 0xFA
// #define DJI_OUI_1 0x0B
// #define DJI_OUI_2 0xBC
// #define DJI_VENDOR_TYPE 0x0D

// typedef struct {
//     uint16_t len;
//     wifi_pkt_rx_ctrl_t rx_ctrl;
//     uint8_t payload[MAX_PKT_SIZE];
// } pkt_item_t;

// // Promiscuous callback
// static void sniffer_cb(void* buf, wifi_promiscuous_pkt_type_t type) {
//     if (type != WIFI_PKT_MGMT) return;

//     const wifi_promiscuous_pkt_t *pkt = buf;
//     if (!pkt || pkt->rx_ctrl.sig_len > MAX_PKT_SIZE) return;

//     pkt_item_t item;
//     item.len = pkt->rx_ctrl.sig_len;
//     item.rx_ctrl = pkt->rx_ctrl;
//     memcpy(item.payload, pkt->payload, item.len);

//     BaseType_t woke = pdFALSE;
//     if (xQueueSendFromISR(pkt_queue, &item, &woke) != pdTRUE) {
//         // If queue is full, make space by dropping the oldest item
//         pkt_item_t dummy;
//         xQueueReceiveFromISR(pkt_queue, &dummy, NULL);
//         xQueueSendFromISR(pkt_queue, &item, &woke);
//     }
//     if (woke) portYIELD_FROM_ISR();
// }

// // Channel hopping task
// static void channel_hop_task(void *pv) {
//     const int chs[] = {1, 6, 11};
//     int idx = 0;
//     while (1) {
//         esp_wifi_set_channel(chs[idx], WIFI_SECOND_CHAN_NONE);
//         vTaskDelay(pdMS_TO_TICKS(400));
//         idx = (idx + 1) % 3;
//     }
// }

// // Helper to append formatted strings to a cJSON array
// static void add_json_block_common(cJSON *parent_array, const uint8_t *data, const char *block_name, uint8_t msg_type, uint8_t version) {
//     cJSON *block_obj = cJSON_CreateObject();
//     if (block_obj == NULL) return;
//     cJSON_AddStringToObject(block_obj, "block_type", block_name);
//     cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
//     cJSON_AddNumberToObject(block_obj, "version", version);
//     cJSON_AddItemToArray(parent_array, block_obj);
// }

// // Parse Basic ID Block and add to JSON
// static void parse_basic_id_and_add_json(cJSON *blocks_array, const uint8_t *data) {
//     uint8_t header = data[0];
//     uint8_t msg_type = (header >> 4) & 0x0F;
//     uint8_t version = header & 0x0F;

//     uint8_t id_ua_type = data[1];
//     uint8_t id_type = (id_ua_type >> 4) & 0x0F;
//     uint8_t ua_type = id_ua_type & 0x0F;

//     char uas_id[21] = {0};
//     memcpy(uas_id, data + 2, 20);
//     // Trim trailing nulls/spaces if any (though usually it's just nulls)
//     for (int i = 19; i >= 0; i--) {
//         if (uas_id[i] == 0 || uas_id[i] == ' ') {
//             uas_id[i] = 0;
//         } else {
//             break;
//         }
//     }

//     const char *id_type_str[] = {"None", "Serial Number", "CAA Registration ID", "UTM ID", "Specific Session ID", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
//     const char *ua_type_str[] = {"None", "Aeroplane", "Multirotor", "Helicopter", "Gyroplane", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};

//     cJSON *block_obj = cJSON_CreateObject();
//     if (block_obj == NULL) return;

//     add_json_block_common(cJSON_CreateArray(), data, "Basic ID", msg_type, version); // Placeholder for common fields, will be added to block_obj
//     cJSON_AddStringToObject(block_obj, "block_type", "Basic ID");
//     cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
//     cJSON_AddNumberToObject(block_obj, "version", version);
//     cJSON_AddNumberToObject(block_obj, "id_type_code", id_type);
//     cJSON_AddStringToObject(block_obj, "id_type_desc", id_type_str[id_type]);
//     cJSON_AddNumberToObject(block_obj, "ua_type_code", ua_type);
//     cJSON_AddStringToObject(block_obj, "ua_type_desc", ua_type_str[ua_type]);
//     cJSON_AddStringToObject(block_obj, "uas_id", strlen(uas_id) > 0 ? uas_id : "");

//     cJSON_AddItemToArray(blocks_array, block_obj);
// }


// // Parse Location/Vector Block and add to JSON
// static void parse_location_and_add_json(cJSON *blocks_array, const uint8_t *data) {
//     uint8_t header = data[0];
//     uint8_t msg_type = (header >> 4) & 0x0F;
//     uint8_t version = header & 0x0F;

//     uint8_t status_byte = data[1];
//     uint8_t op_status = (status_byte >> 4) & 0x0F;
//     bool height_type_agl = (status_byte & 0x04) != 0; // 0: HAE, 1: AGL
//     bool speed_mult = (status_byte & 0x01) != 0;

//     uint8_t direction = data[2];
//     uint8_t ground_speed_raw = data[3];
//     int8_t vertical_speed_raw = (int8_t)data[4];

//     int32_t lat_raw = data[5] | (data[6] << 8) | (data[7] << 16) | (data[8] << 24);
//     int32_t lon_raw = data[9] | (data[10] << 8) | (data[11] << 16) | (data[12] << 24);

//     uint16_t pressure_alt_raw = data[13] | (data[14] << 8);
//     uint16_t geodetic_alt_raw = data[15] | (data[16] << 8);
//     uint16_t height_raw = data[17] | (data[18] << 8);

//     uint16_t timestamp_raw = data[21] | (data[22] << 8);

//     const char *op_status_str[] = {"Undeclared", "Ground", "Airborne", "Emergency"};

//     float speed_factor = speed_mult ? 0.75f : 0.25f; // m/s
//     float vert_speed_factor = 0.5f; // m/s
//     float alt_factor = 0.5f; // m
//     float coord_factor = 10000000.0; // degrees

//     cJSON *block_obj = cJSON_CreateObject();
//     if (block_obj == NULL) return;

//     cJSON_AddStringToObject(block_obj, "block_type", "Location/Vector");
//     cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
//     cJSON_AddNumberToObject(block_obj, "version", version);
//     cJSON_AddStringToObject(block_obj, "op_status", op_status < 4 ? op_status_str[op_status] : "Unknown");
//     cJSON_AddNumberToObject(block_obj, "direction_deg", direction);
//     cJSON_AddNumberToObject(block_obj, "ground_speed_mps", ground_speed_raw * speed_factor);
//     cJSON_AddNumberToObject(block_obj, "vertical_speed_mps", vertical_speed_raw * vert_speed_factor);
//     cJSON_AddNumberToObject(block_obj, "latitude_deg", lat_raw / coord_factor);
//     cJSON_AddNumberToObject(block_obj, "longitude_deg", lon_raw / coord_factor);
//     cJSON_AddNumberToObject(block_obj, "pressure_altitude_m", (pressure_alt_raw * alt_factor) - 1000.0f);
//     cJSON_AddNumberToObject(block_obj, "geodetic_altitude_m", (geodetic_alt_raw * alt_factor) - 1000.0f);
//     cJSON_AddNumberToObject(block_obj, "height_m", (height_raw * alt_factor) - 1000.0f);
//     cJSON_AddStringToObject(block_obj, "height_type", height_type_agl ? "AGL" : "HAE");
//     cJSON_AddNumberToObject(block_obj, "timestamp_s", timestamp_raw * 0.1f);

//     cJSON_AddItemToArray(blocks_array, block_obj);
// }

// // Parse System Block and add to JSON
// static void parse_system_and_add_json(cJSON *blocks_array, const uint8_t *data) {
//     uint8_t header = data[0];
//     uint8_t msg_type = (header >> 4) & 0x0F;
//     uint8_t version = header & 0x0F;

//     uint8_t flags = data[1];
//     uint8_t op_loc_type = flags & 0x03;

//     int32_t op_lat_raw = data[2] | (data[3] << 8) | (data[4] << 16) | (data[5] << 24);
//     int32_t op_lon_raw = data[6] | (data[7] << 8) | (data[8] << 16) | (data[9] << 24);

//     uint16_t area_count = data[10] | (data[11] << 8);
//     uint8_t area_radius = data[12];
//     uint16_t area_ceiling_raw = data[13] | (data[14] << 8);
//     uint16_t area_floor_raw = data[15] | (data[16] << 8);

//     const char *op_loc_str[] = {"Take-Off", "Live GNSS", "Fixed", "Reserved"};
//     float alt_factor = 0.5f; // m
//     float coord_factor = 10000000.0; // degrees

//     cJSON *block_obj = cJSON_CreateObject();
//     if (block_obj == NULL) return;

//     cJSON_AddStringToObject(block_obj, "block_type", "System");
//     cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
//     cJSON_AddNumberToObject(block_obj, "version", version);
//     cJSON_AddStringToObject(block_obj, "op_location_type", op_loc_type < 4 ? op_loc_str[op_loc_type] : "Unknown");
//     cJSON_AddNumberToObject(block_obj, "op_latitude_deg", op_lat_raw / coord_factor);
//     cJSON_AddNumberToObject(block_obj, "op_longitude_deg", op_lon_raw / coord_factor);
//     cJSON_AddNumberToObject(block_obj, "area_count", area_count);
//     cJSON_AddNumberToObject(block_obj, "area_radius_m", area_radius * 10);
//     cJSON_AddNumberToObject(block_obj, "area_ceiling_m", (area_ceiling_raw * alt_factor) - 1000.0f);
//     cJSON_AddNumberToObject(block_obj, "area_floor_m", (area_floor_raw * alt_factor) - 1000.0f);

//     cJSON_AddItemToArray(blocks_array, block_obj);
// }

// // Parse Unknown Block type and add to JSON
// static void parse_unknown_block_and_add_json(cJSON *blocks_array, const uint8_t *data, uint8_t msg_type) {
//     char hex_str[76] = {0}; // 25 bytes * 3 chars/byte + 1 for null
//     for (int i = 0; i < 25; i++) {
//         sprintf(hex_str + i*3, "%02X ", data[i]);
//     }
//     hex_str[75] = '\0'; // Ensure null termination

//     cJSON *block_obj = cJSON_CreateObject();
//     if (block_obj == NULL) return;

//     cJSON_AddStringToObject(block_obj, "block_type", "Unknown");
//     cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
//     cJSON_AddStringToObject(block_obj, "raw_data_hex", hex_str);

//     cJSON_AddItemToArray(blocks_array, block_obj);
// }


// static void sniffer_task(void *pv) {
//     pkt_item_t item;
//     uint32_t total_packets = 0;
//     uint32_t valid_packets = 0;
//     TickType_t stats_timer = xTaskGetTickCount();

//     for (;;) {
//         if (xQueueReceive(pkt_queue, &item, pdMS_TO_TICKS(100)) != pdTRUE) {
//             continue;
//         }

//         total_packets++;
//         const uint8_t *p = item.payload;
//         int len = item.len;

//         // Check for Beacon frame
//         if (len < 36 || (p[0] & 0xFC) != 0x80) { // Frame Control, bits 2,3 = 00 (management frame)
//             continue;
//         }

//         // Search for DJI Vendor IE (Element ID 0xDD)
//         int pos = 36; // Start searching after fixed-length beacon frame components

//         while (pos + 2 < len) {
//             uint8_t eid = p[pos];      // Element ID
//             uint8_t elen = p[pos + 1]; // Element Length

//             if (pos + 2 + elen > len) break; // Ensure element data fits within packet

//             if (eid == 0xDD && elen >= 7) { // Vendor Specific IE (0xDD) and minimum length for OUI + Type
//                 const uint8_t *data = p + pos + 2; // Pointer to IE data (after EID and Length)

//                 // Check for DJI OUI and Vendor Type
//                 if (data[0] == DJI_OUI_0 && data[1] == DJI_OUI_1 &&
//                     data[2] == DJI_OUI_2 && data[3] == DJI_VENDOR_TYPE) {

//                     valid_packets++;

//                     // Create root JSON object for this Wi-Fi detection
//                     cJSON *root = cJSON_CreateObject();
//                     if (root == NULL) {
//                         ESP_LOGE(TAG, "Failed to create cJSON root for Wi-Fi data.");
//                         goto cleanup_wifi_json;
//                     }

//                     cJSON_AddStringToObject(root, "source", "WIFI_DRONE");
//                     cJSON_AddNumberToObject(root, "channel", item.rx_ctrl.channel);
//                     cJSON_AddNumberToObject(root, "rssi_dbm", item.rx_ctrl.rssi);

//                     // Extract SSID
//                     char ssid[33] = {0};
//                     int ssid_pos = 36;
//                     while (ssid_pos + 2 < len) {
//                         uint8_t ssid_eid = p[ssid_pos];
//                         uint8_t ssid_elen = p[ssid_pos + 1];
//                         if (ssid_pos + 2 + ssid_elen > len) break;
//                         if (ssid_eid == 0x00) { // SSID Element ID is 0
//                             int copy_len = (ssid_elen < 32) ? ssid_elen : 32;
//                             memcpy(ssid, p + ssid_pos + 2, copy_len);
//                             ssid[copy_len] = '\0';
//                             break;
//                         }
//                         ssid_pos += 2 + ssid_elen;
//                     }
//                     cJSON_AddStringToObject(root, "ssid", strlen(ssid) ? ssid : "");

//                     // Extract Source MAC Address (bytes 10-15 in the 802.11 frame)
//                     char mac_str[18];
//                     snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
//                              p[10], p[11], p[12], p[13], p[14], p[15]);
//                     cJSON_AddStringToObject(root, "source_mac", mac_str);

//                     uint8_t counter = data[4];
//                     uint8_t msg_size = data[6]; // Expected 25 bytes per message block
//                     uint8_t msg_count = data[7]; // Number of message blocks

//                     cJSON_AddNumberToObject(root, "message_counter", counter);
//                     cJSON_AddNumberToObject(root, "total_messages", msg_count);

//                     if (msg_size != 25) {
//                         ESP_LOGW(TAG, "Warning: Non-standard message size %d for DJI Remote ID IE.", msg_size);
//                         cJSON_AddStringToObject(root, "warning", "Non-standard message size");
//                         // Decide if you want to skip processing blocks or try anyway
//                         goto cleanup_wifi_json;
//                     }

//                     if (elen < 8 + msg_size * msg_count) {
//                         ESP_LOGW(TAG, "Warning: IE too short for %d messages. Expected %d bytes, got %d.",
//                                  msg_count, 8 + msg_size * msg_count, elen);
//                         cJSON_AddStringToObject(root, "warning", "IE too short for messages");
//                         goto cleanup_wifi_json;
//                     }

//                     cJSON *blocks_array = cJSON_CreateArray();
//                     if (blocks_array == NULL) {
//                         ESP_LOGE(TAG, "Failed to create cJSON array for blocks.");
//                         goto cleanup_wifi_json;
//                     }
//                     cJSON_AddItemToObject(root, "message_blocks", blocks_array);

//                     // Parse each 25-byte message block
//                     const uint8_t *block_data = data + 8; // Start of the first message block
//                     for (int i = 0; i < msg_count; i++) {
//                         uint8_t header = block_data[0];
//                         uint8_t msg_type = (header >> 4) & 0x0F;

//                         switch (msg_type) {
//                             case 0:    // Basic ID
//                                 parse_basic_id_and_add_json(blocks_array, block_data);
//                                 break;
//                             case 1:    // Location/Vector
//                                 parse_location_and_add_json(blocks_array, block_data);
//                                 break;
//                             case 4:    // System
//                                 parse_system_and_add_json(blocks_array, block_data);
//                                 break;
//                             // Add other message types if needed
//                             default:
//                                 parse_unknown_block_and_add_json(blocks_array, block_data, msg_type);
//                                 break;
//                         }
//                         block_data += msg_size; // Move to the next message block
//                     }

//                     char *json_string = cJSON_PrintUnformatted(root); // Generate compact JSON string
//                     if (json_string == NULL) {
//                         ESP_LOGE(TAG, "Failed to print cJSON object for Wi-Fi data.");
//                         goto cleanup_wifi_json;
//                     }

//                     // Print to console
//                     ESP_LOGI(TAG, "==================== WIFI_DRONE: UAV Remote ID Detected ====================");
//                     ESP_LOGI(TAG, "JSON Output: %s", json_string);
//                     ESP_LOGI(TAG, "============================================================================");

//                     // Forward the JSON string over UART1
//                     uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
//                     uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // Add a newline for separation

//                     free(json_string); // Free the string allocated by cJSON_PrintUnformatted

//                 cleanup_wifi_json:
//                     if (root != NULL) {
//                         cJSON_Delete(root); // Free the cJSON object and all its children
//                     }
//                     break; // Processed one DJI IE, move to next Wi-Fi packet
//                 }
//             }
//             pos += 2 + elen; // Move to the next IE
//         }

//         // Print statistics every 10 seconds
//         TickType_t now = xTaskGetTickCount();
//         if (now - stats_timer >= pdMS_TO_TICKS(10000)) {
//             ESP_LOGI(TAG, "Stats: %lu total, %lu Remote ID packets in 10s",
//                 (unsigned long)total_packets, (unsigned long)valid_packets);
//             total_packets = valid_packets = 0;
//             stats_timer = now;
//         }
//     }
// }

// // --- UART Initialization ---
// void init_uarts(void) {
//     uart_config_t uart2_config = {
//         .baud_rate = UART_BAUD_RATE,
//         .data_bits = UART_DATA_8_BITS,
//         .parity = UART_PARITY_DISABLE,
//         .stop_bits = UART_STOP_BITS_1,
//         .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
//         .source_clk = UART_SCLK_DEFAULT,
//     };
//     ESP_ERROR_CHECK(uart_driver_install(UART2_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart2_queue, 0));
//     ESP_ERROR_CHECK(uart_param_config(UART2_NUM, &uart2_config));
//     ESP_ERROR_CHECK(uart_set_pin(UART2_NUM, UART_PIN_NO_CHANGE, UART2_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
//     ESP_LOGI(TAG, "UART2 driver installed for RX on GPIO%d", UART2_RX_PIN);

//     uart_config_t forward_uart_config = {
//         .baud_rate = UART1_BAUD_RATE,
//         .data_bits = UART_DATA_8_BITS,
//         .parity = UART_PARITY_DISABLE,
//         .stop_bits = UART_STOP_BITS_1,
//         .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
//         .source_clk = UART_SCLK_DEFAULT,
//     };
//     ESP_ERROR_CHECK(uart_driver_install(FORWARD_UART_NUM, UART_BUF_SIZE, 0, 0, NULL, 0));
//     ESP_ERROR_CHECK(uart_param_config(FORWARD_UART_NUM, &forward_uart_config));
//     ESP_ERROR_CHECK(uart_set_pin(FORWARD_UART_NUM, FORWARD_UART_TX_PIN, FORWARD_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
//     ESP_LOGI(TAG, "Forwarding UART%d driver installed for TX on GPIO%d", FORWARD_UART_NUM, FORWARD_UART_TX_PIN);
// }

// // --- Main Application ---
// void app_main(void) {
//     ESP_LOGI(TAG, "ESP32-S3 Drone Detection Combo Application Starting...");

//     // Initialize NVS
//     esp_err_t ret = nvs_flash_init();
//     if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
//         ESP_ERROR_CHECK(nvs_flash_erase());
//         ret = nvs_flash_init();
//     }
//     ESP_ERROR_CHECK(ret);

//     ESP_ERROR_CHECK(esp_netif_init());
//     ESP_ERROR_CHECK(esp_event_loop_create_default());

//     // Initialize UARTs
//     init_uarts();

//     // Initialize Wi-Fi
//     wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
//     ESP_ERROR_CHECK(esp_wifi_init(&cfg));
//     ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
//     ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL));
//     ESP_ERROR_CHECK(esp_wifi_start());

//     // Create Wi-Fi packet queue
//     pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
//     if (!pkt_queue) {
//         ESP_LOGE(TAG, "Failed to create packet queue for Wi-Fi sniffer");
//         return;
//     }

//     // Set promiscuous mode for Wi-Fi
//     ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
//     ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));

//     wifi_promiscuous_filter_t filter = {
//         .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT // Only capture management frames (where beacons reside)
//     };
//     ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

//     // Create tasks
//     xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 12, NULL);
//     xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
//     xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);

//     ESP_LOGI(TAG, "Application started. Waiting for data from UART2 and sniffing Wi-Fi...");
// }




#include <stdio.h>
#include <string.h>
#include <stdlib.h> // For atoi, strtol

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

// 引入 cJSON 库
#include "cJSON.h"

// --- Common TAG ---
static const char *TAG = "DRONE_DETECTOR_COMBO";

// --- UART Configuration ---
// UART2 for receiving from detection board
#define UART2_NUM UART_NUM_2
#define UART2_TX_PIN (GPIO_NUM_15) // Change this to your actual pin
#define UART2_RX_PIN (GPIO_NUM_16) // Change this to your actual pin

// UART1 for forwarding processed data
#define FORWARD_UART_NUM UART_NUM_1
#define FORWARD_UART_TX_PIN (GPIO_NUM_17) // Change this to your actual pin43,44
#define FORWARD_UART_RX_PIN (GPIO_NUM_18) // Change this to your actual pin, or UART_PIN_NO_CHANGE if not used for RX

#define UART_BAUD_RATE 115200
#define UART1_BAUD_RATE 9600
#define UART_BUF_SIZE (1024)
#define LINE_BUF_SIZE (128)

// --- Buzzer Configuration ---
#define BUZZER_GPIO GPIO_NUM_4 // 蜂鸣器连接的GPIO引脚
// 蜂鸣器开启和关闭的持续时间 (为了实现“滴”声效果)
#define BUZZER_ON_DURATION_MS  pdMS_TO_TICKS(200) // 蜂鸣器鸣叫时长 (200毫秒)
#define BUZZER_OFF_DURATION_MS pdMS_TO_TICKS(800) // 蜂鸣器间隔时长 (800毫秒)

// --- Global Flag for Drone Detection ---
// 用于指示是否检测到无人机信号的全局标志
static volatile bool drone_detected_flag = false;
// 用于记录最后一次检测到无人机信号的时间
static TickType_t last_drone_detection_tick = 0;

// --- Drone Detection Board Data Parsing ---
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

// --- Buzzer Control Functions ---
// 初始化蜂鸣器GPIO
void buzzer_init(void) {
    gpio_reset_pin(BUZZER_GPIO);
    /* Set the GPIO as a push/pull output mode */
    gpio_set_direction(BUZZER_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_GPIO, 0); // 初始状态确保蜂鸣器关闭
    ESP_LOGI(TAG, "Buzzer GPIO%d initialized.", BUZZER_GPIO);
}

// 开启蜂鸣器
void buzzer_on(void) {
    gpio_set_level(BUZZER_GPIO, 1);
    // ESP_LOGI(TAG, "Buzzer ON.");
}

// 关闭蜂鸣器
void buzzer_off(void) {
    gpio_set_level(BUZZER_GPIO, 0);
    // ESP_LOGI(TAG, "Buzzer OFF.");
}

// --- UART Data Processing and Forwarding ---
static QueueHandle_t uart2_queue;
static char uart2_line_buffer[LINE_BUF_SIZE];
static int uart2_line_buffer_idx = 0;

static void process_and_forward_uart_data(const char *data_line) {
    ESP_LOGD(TAG, "Raw data from UART2: [%s]", data_line);

    if (strlen(data_line) < 15 || data_line[0] != 'F' || data_line[5] != 'R' || data_line[9] != 'T' || data_line[12] != 'C') {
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

    const char* type_desc = get_drone_description(type_code);

    // 构建 JSON 对象
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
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
    if (json_string == NULL) {
        ESP_LOGE(TAG, "Failed to print cJSON object for UART data.");
        cJSON_Delete(root);
        return;
    }

    ESP_LOGI(TAG, "Processed UART Data (JSON): %s", json_string);
    uart_write_bytes(FORWARD_UART_NUM, json_string, strlen(json_string));
    uart_write_bytes(FORWARD_UART_NUM, "\r\n", 2); // 添加换行符

    // 如果通过UART检测到无人机信号，设置标志并更新时间
    if (freq > 0 || rssi != 0 || type_code != 0x00) { // 假设任何非默认值表示检测到
        drone_detected_flag = true;
        last_drone_detection_tick = xTaskGetTickCount();
        ESP_LOGI(TAG, "Drone detected via UART! Setting flag.");
    }

    cJSON_Delete(root); // 释放 cJSON 对象及其所有子项
    free(json_string);  // 释放 cJSON_PrintUnformatted 分配的内存
}

static void uart2_rx_task(void *arg) {
    uart_event_t event;
    uint8_t *data_tmp = (uint8_t *)malloc(UART_BUF_SIZE);
    if (data_tmp == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for UART data buffer");
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "UART2 RX task started.");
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

// --- WiFi Sniffer Configuration ---
static QueueHandle_t pkt_queue;

#define MAX_PKT_SIZE 512
// #define MIN_PRINT_INTERVAL      pdMS_TO_TICKS(100) // Not directly used with JSON output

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
    // Trim trailing nulls/spaces if any (though usually it's just nulls)
    for (int i = 19; i >= 0; i--) {
        if (uas_id[i] == 0 || uas_id[i] == ' ') {
            uas_id[i] = 0;
        } else {
            break;
        }
    }

    const char *id_type_str[] = {"None", "Serial Number", "CAA Registration ID", "UTM ID", "Specific Session ID", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
    const char *ua_type_str[] = {"None", "Aeroplane", "Multirotor", "Helicopter", "Gyroplane", "Reserved5", "Reserved6", "Reserved7", "Reserved8", "Reserved9", "Reserved10", "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};

    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;

    // The original `add_json_block_common` call here was adding to a temporary array.
    // We want to add these common fields directly to the `block_obj`.
    // Instead of calling `add_json_block_common`, we directly add the fields.
    cJSON_AddStringToObject(block_obj, "block_type", "Basic ID");
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddNumberToObject(block_obj, "id_type_code", id_type);
    cJSON_AddStringToObject(block_obj, "id_type_desc", id_type_str[id_type]);
    cJSON_AddNumberToObject(block_obj, "ua_type_code", ua_type);
    cJSON_AddStringToObject(block_obj, "ua_type_desc", ua_type_str[ua_type]);
    cJSON_AddStringToObject(block_obj, "uas_id", strlen(uas_id) > 0 ? uas_id : "");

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
            uint8_t eid = p[pos];      // Element ID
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
                    ESP_LOGI(TAG, "Drone detected via Wi-Fi Sniffer! Setting flag.");

                    // Create root JSON object for this Wi-Fi detection
                    cJSON *root = cJSON_CreateObject();
                    if (root == NULL) {
                        ESP_LOGE(TAG, "Failed to create cJSON root for Wi-Fi data.");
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
                        ESP_LOGW(TAG, "Warning: Non-standard message size %d for DJI Remote ID IE.", msg_size);
                        cJSON_AddStringToObject(root, "warning", "Non-standard message size");
                        // Decide if you want to skip processing blocks or try anyway
                        goto cleanup_wifi_json;
                    }

                    if (elen < 8 + msg_size * msg_count) {
                        ESP_LOGW(TAG, "Warning: IE too short for %d messages. Expected %d bytes, got %d.",
                                 msg_count, 8 + msg_size * msg_count, elen);
                        cJSON_AddStringToObject(root, "warning", "IE too short for messages");
                        goto cleanup_wifi_json;
                    }

                    cJSON *blocks_array = cJSON_CreateArray();
                    if (blocks_array == NULL) {
                        ESP_LOGE(TAG, "Failed to create cJSON array for blocks.");
                        goto cleanup_wifi_json;
                    }
                    cJSON_AddItemToObject(root, "message_blocks", blocks_array);

                    // Parse each 25-byte message block
                    const uint8_t *block_data = data + 8; // Start of the first message block
                    for (int i = 0; i < msg_count; i++) {
                        uint8_t header = block_data[0];
                        uint8_t msg_type = (header >> 4) & 0x0F;

                        switch (msg_type) {
                            case 0:    // Basic ID
                                parse_basic_id_and_add_json(blocks_array, block_data);
                                break;
                            case 1:    // Location/Vector
                                parse_location_and_add_json(blocks_array, block_data);
                                break;
                            case 4:    // System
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
                        ESP_LOGE(TAG, "Failed to print cJSON object for Wi-Fi data.");
                        goto cleanup_wifi_json;
                    }

                    // Print to console
                    ESP_LOGI(TAG, "==================== WIFI_DRONE: UAV Remote ID Detected ====================");
                    ESP_LOGI(TAG, "JSON Output: %s", json_string);
                    ESP_LOGI(TAG, "============================================================================");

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
            ESP_LOGI(TAG, "Stats: %lu total, %lu Remote ID packets in 10s",
                (unsigned long)total_packets, (unsigned long)valid_packets);
            total_packets = valid_packets = 0;
            stats_timer = now;
        }
    }
}

// --- Buzzer Control Task ---
// 蜂鸣器控制任务
static void buzzer_control_task(void *arg) {
    // 蜂鸣器将持续鸣叫，直到 DETECTION_TIMEOUT_MS 毫秒内没有新的检测
    const TickType_t DETECTION_TIMEOUT_MS = pdMS_TO_TICKS(5000); // 检测到无人机信号的超时时间

    for (;;) {
        TickType_t current_tick = xTaskGetTickCount();

        // 如果检测到无人机信号的标志为true，并且在设定的超时时间内有新的检测
        if (drone_detected_flag && (current_tick - last_drone_detection_tick) < DETECTION_TIMEOUT_MS) {
            buzzer_on(); // 开启蜂鸣器
            vTaskDelay(BUZZER_ON_DURATION_MS); // 鸣叫指定时长

            buzzer_off(); // 关闭蜂鸣器
            vTaskDelay(BUZZER_OFF_DURATION_MS); // 间隔指定时长
        } else {
            // 如果没有检测到无人机信号，或者已经超过了超时时间
            buzzer_off(); // 确保蜂鸣器关闭
            drone_detected_flag = false; // 重置标志，等待下一次检测
            vTaskDelay(pdMS_TO_TICKS(100)); // 短暂延时，避免空转占用CPU
        }
    }
}


// --- UART Initialization ---
void init_uarts(void) {
    uart_config_t uart2_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(UART2_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart2_queue, 0));
    ESP_ERROR_CHECK(uart_param_config(UART2_NUM, &uart2_config));
    ESP_ERROR_CHECK(uart_set_pin(UART2_NUM, UART_PIN_NO_CHANGE, UART2_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(TAG, "UART2 driver installed for RX on GPIO%d", UART2_RX_PIN);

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
    ESP_LOGI(TAG, "Forwarding UART%d driver installed for TX on GPIO%d", FORWARD_UART_NUM, FORWARD_UART_TX_PIN);
}

// --- Main Application ---
void app_main(void) {
    ESP_LOGI(TAG, "ESP32-S3 Drone Detection Combo Application Starting...");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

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

    // Initialize Buzzer GPIO
    buzzer_init();

    // Create tasks
    xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 12, NULL);
    xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
    xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
    xTaskCreate(buzzer_control_task, "buzzer_control_task", 2048, NULL, 6, NULL); // 创建蜂鸣器控制任务

    ESP_LOGI(TAG, "Application started. Waiting for data from UART2 and sniffing Wi-Fi...");
}
