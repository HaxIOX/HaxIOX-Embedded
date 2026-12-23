// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_log.h"
// #include <string.h>
// #include <stdlib.h>
// #include "esp_wifi_types.h"
// #include "esp_wifi.h"
// #include "nvs_flash.h"
// #include "esp_netif.h"
// #include "esp_event.h"

// static const char *TAG = "uav_sniffer";
// static QueueHandle_t pkt_queue;

// #define MAX_PKT_SIZE           512
// #define MIN_PRINT_INTERVAL     pdMS_TO_TICKS(100)

// // DJI Vendor IE标识
// #define DJI_OUI_0              0xFA
// #define DJI_OUI_1              0x0B  
// #define DJI_OUI_2              0xBC
// #define DJI_VENDOR_TYPE        0x0D

// typedef struct {
//     uint16_t             len;
//     wifi_pkt_rx_ctrl_t   rx_ctrl;
//     uint8_t              payload[MAX_PKT_SIZE];
// } pkt_item_t;

// // Promiscuous回调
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
//         pkt_item_t dummy;
//         xQueueReceiveFromISR(pkt_queue, &dummy, NULL);
//         xQueueSendFromISR(pkt_queue, &item, &woke);
//     }
//     if (woke) portYIELD_FROM_ISR();
// }

// // 信道跳转任务
// static void channel_hop_task(void *pv) {
//     const int chs[] = {1, 6, 11};
//     int idx = 0;
//     while (1) {
//         esp_wifi_set_channel(chs[idx], WIFI_SECOND_CHAN_NONE);
//         vTaskDelay(pdMS_TO_TICKS(400));
//         idx = (idx + 1) % 3;
//     }
// }

// // 解析Basic ID Block
// static void parse_basic_id(const uint8_t *data, int block_num) {
//     uint8_t header = data[0];
//     uint8_t msg_type = (header >> 4) & 0x0F;
//     uint8_t version = header & 0x0F;
    
//     uint8_t id_ua_type = data[1];
//     uint8_t id_type = (id_ua_type >> 4) & 0x0F;
//     uint8_t ua_type = id_ua_type & 0x0F;
    
//     // 解析UAS ID (20字节)
//     char uas_id[21] = {0};
//     memcpy(uas_id, data + 2, 20);
    
//     // 去除末尾的0x00填充
//     for (int i = 19; i >= 0; i--) {
//         if (uas_id[i] == 0) {
//             uas_id[i] = 0;
//         } else {
//             break;
//         }
//     }
    
//     const char *id_type_str[] = {"None", "Serial Number", "CAA Registration ID", 
//                                 "UTM ID", "Specific Session ID", "Reserved5", "Reserved6", 
//                                 "Reserved7", "Reserved8", "Reserved9", "Reserved10", 
//                                 "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
//     const char *ua_type_str[] = {"None", "Aeroplane", "Multirotor", "Helicopter", 
//                                  "Gyroplane", "Reserved5", "Reserved6", "Reserved7", 
//                                  "Reserved8", "Reserved9", "Reserved10", "Reserved11", 
//                                  "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
    
//     ESP_LOGI(TAG, "Basic ID Block:");
//     ESP_LOGI(TAG, "  Message Type: %d (Basic ID), Version: %d", msg_type, version);
//     ESP_LOGI(TAG, "  ID Type: %d (%s)", id_type, id_type_str[id_type]);
//     ESP_LOGI(TAG, "  UA Type: %d (%s)", ua_type, ua_type_str[ua_type]);
//     ESP_LOGI(TAG, "  UAS ID: %s", strlen(uas_id) > 0 ? uas_id : "<empty>");
// }

// // 解析Location/Vector Block
// static void parse_location(const uint8_t *data, int block_num) {
//     uint8_t header = data[0];
//     uint8_t msg_type = (header >> 4) & 0x0F;
//     uint8_t version = header & 0x0F;
    
//     uint8_t status = data[1];
//     uint8_t op_status = (status >> 4) & 0x0F;
//     bool height_type = (status & 0x04) != 0;
//     bool ew_direction = (status & 0x02) != 0;
//     bool speed_mult = (status & 0x01) != 0;
    
//     uint8_t direction = data[2];
//     uint8_t ground_speed = data[3];
//     int8_t vertical_speed = (int8_t)data[4];
    
//     // 解析坐标 (小端序)
//     int32_t lat = data[5] | (data[6] << 8) | (data[7] << 16) | (data[8] << 24);
//     int32_t lon = data[9] | (data[10] << 8) | (data[11] << 16) | (data[12] << 24);
    
//     // 解析高度 (小端序)
//     uint16_t pressure_alt = data[13] | (data[14] << 8);
//     uint16_t geodetic_alt = data[15] | (data[16] << 8);
//     uint16_t height = data[17] | (data[18] << 8);
    
//     uint8_t accuracy = data[19];
//     uint8_t h_accuracy = accuracy & 0x0F;
//     uint8_t v_accuracy = (accuracy >> 4) & 0x0F;
    
//     uint16_t timestamp = data[21] | (data[22] << 8);
    
//     const char *status_names[] = {"Undeclared", "Ground", "Airborne", "Emergency"};
    
//     float speed_factor = speed_mult ? 0.75f : 0.25f;
    
//     ESP_LOGI(TAG, "Location/Vector Block:");
//     ESP_LOGI(TAG, "  Message Type: %d (Location), Version: %d", msg_type, version);
//     ESP_LOGI(TAG, "  Status: %s", op_status < 4 ? status_names[op_status] : "Unknown");
//     ESP_LOGI(TAG, "  Direction: %d°", direction);
//     ESP_LOGI(TAG, "  Ground Speed: %.2f m/s", ground_speed * speed_factor);
//     ESP_LOGI(TAG, "  Vertical Speed: %.1f m/s", vertical_speed * 0.5f);
//     ESP_LOGI(TAG, "  Latitude: %.7f°", lat / 10000000.0);
//     ESP_LOGI(TAG, "  Longitude: %.7f°", lon / 10000000.0);
//     ESP_LOGI(TAG, "  Pressure Altitude: %.1f m", (pressure_alt * 0.5f) - 1000.0f);
//     ESP_LOGI(TAG, "  Geodetic Altitude: %.1f m", (geodetic_alt * 0.5f) - 1000.0f);
//     ESP_LOGI(TAG, "  Height: %.1f m (%s)", (height * 0.5f) - 1000.0f, height_type ? "AGL" : "HAE");
//     ESP_LOGI(TAG, "  Timestamp: %.1f s", timestamp * 0.1f);
// }

// // 解析System Block
// static void parse_system(const uint8_t *data, int block_num) {
//     uint8_t header = data[0];
//     uint8_t msg_type = (header >> 4) & 0x0F;
//     uint8_t version = header & 0x0F;
    
//     uint8_t flags = data[1];
//     uint8_t op_loc_type = flags & 0x03;
    
//     // 操作员位置 (小端序)
//     int32_t op_lat = data[2] | (data[3] << 8) | (data[4] << 16) | (data[5] << 24);
//     int32_t op_lon = data[6] | (data[7] << 8) | (data[8] << 16) | (data[9] << 24);
    
//     uint16_t area_count = data[10] | (data[11] << 8);
//     uint8_t area_radius = data[12];
//     uint16_t area_ceiling = data[13] | (data[14] << 8);
//     uint16_t area_floor = data[15] | (data[16] << 8);
    
//     const char *op_loc_str[] = {"Take-Off", "Live GNSS", "Fixed", "Reserved"};
    
//     ESP_LOGI(TAG, "System Block:");
//     ESP_LOGI(TAG, "  Message Type: %d (System), Version: %d", msg_type, version);
//     ESP_LOGI(TAG, "  Operator Location Type: %s", op_loc_type < 4 ? op_loc_str[op_loc_type] : "Unknown");
//     ESP_LOGI(TAG, "  Operator Latitude: %.7f°", op_lat / 10000000.0);
//     ESP_LOGI(TAG, "  Operator Longitude: %.7f°", op_lon / 10000000.0);
//     ESP_LOGI(TAG, "  Area Count: %d", area_count);
//     ESP_LOGI(TAG, "  Area Radius: %d m", area_radius * 10);
//     ESP_LOGI(TAG, "  Area Ceiling: %.1f m", (area_ceiling * 0.5f) - 1000.0f);
//     ESP_LOGI(TAG, "  Area Floor: %.1f m", (area_floor * 0.5f) - 1000.0f);
// }

// // 解析未知Block类型
// static void parse_unknown_block(const uint8_t *data, int block_num, uint8_t msg_type) {
//     char hex_str[76] = {0};
//     for (int i = 0; i < 25 && i < 25; i++) {
//         sprintf(hex_str + i*3, "%02X ", data[i]);
//     }
//     ESP_LOGI(TAG, "Unknown Block (Type %d):", msg_type);
//     ESP_LOGI(TAG, "  Raw Data: %s", hex_str);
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

//         // 检查是否为Beacon帧
//         if (len < 36 || (p[0] & 0xFC) != 0x80) {
//             continue;
//         }

//         // 查找DJI Vendor IE
//         int pos = 36;
        
//         while (pos + 2 < len) {
//             uint8_t eid = p[pos];
//             uint8_t elen = p[pos + 1];
            
//             if (pos + 2 + elen > len) break;
            
//             if (eid == 0xDD && elen >= 7) {
//                 const uint8_t *data = p + pos + 2;
                
//                 if (data[0] == DJI_OUI_0 && data[1] == DJI_OUI_1 && 
//                     data[2] == DJI_OUI_2 && data[3] == DJI_VENDOR_TYPE) {
                    
//                     valid_packets++;
                    
//                     // 提取SSID
//                     char ssid[33] = {0};
//                     char mac_str[18];
//                     int ssid_pos = 36;
                    
//                     while (ssid_pos + 2 < len) {
//                         uint8_t ssid_eid = p[ssid_pos], ssid_elen = p[ssid_pos + 1];
//                         if (ssid_pos + 2 + ssid_elen > len) break;
//                         if (ssid_eid == 0) {
//                             int copy_len = (ssid_elen < 32) ? ssid_elen : 32;
//                             memcpy(ssid, p + ssid_pos + 2, copy_len);
//                             ssid[copy_len] = 0;
//                             break;
//                         }
//                         ssid_pos += 2 + ssid_elen;
//                     }
                    
//                     snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
//                         p[10], p[11], p[12], p[13], p[14], p[15]);
                    
//                     uint8_t counter = data[4];
//                     uint8_t msg_size = data[6];
//                     uint8_t msg_count = data[7];
                    
//                     // 简化输出格式
//                     ESP_LOGI(TAG, "==================== UAV Remote ID Detected ====================");
//                     ESP_LOGI(TAG, "Channel: %d | RSSI: %d dBm | SSID: %s", 
//                              item.rx_ctrl.channel, item.rx_ctrl.rssi, 
//                              strlen(ssid) ? ssid : "<hidden>");
//                     ESP_LOGI(TAG, "Source MAC: %s | Counter: %d | Messages: %d", 
//                              mac_str, counter, msg_count);
//                     ESP_LOGI(TAG, "----------------------------------------------------------------");
                    
//                     if (msg_size != 25) {
//                         ESP_LOGW(TAG, "Warning: Non-standard message size %d", msg_size);
//                         break;
//                     }
                    
//                     if (elen < 8 + msg_size * msg_count) {
//                         ESP_LOGW(TAG, "Warning: IE too short for %d messages", msg_count);
//                         break;
//                     }
                    
//                     // 解析每个25字节消息块
//                     const uint8_t *block_data = data + 8;
//                     for (int i = 0; i < msg_count; i++) {
//                         uint8_t header = block_data[0];
//                         uint8_t msg_type = (header >> 4) & 0x0F;
                        
//                         switch (msg_type) {
//                             case 0:  // Basic ID
//                                 parse_basic_id(block_data, i);
//                                 break;
//                             case 1:  // Location/Vector
//                                 parse_location(block_data, i);
//                                 break;
//                             case 4:  // System
//                                 parse_system(block_data, i);
//                                 break;
//                             default:
//                                 parse_unknown_block(block_data, i, msg_type);
//                                 break;
//                         }
                        
//                         if (i < msg_count - 1) {
//                             ESP_LOGI(TAG, "");  // 空行分隔
//                         }
                        
//                         block_data += msg_size;
//                     }
                    
//                     ESP_LOGI(TAG, "================================================================");
//                     ESP_LOGI(TAG, "");
//                     break;
//                 }
//             }
            
//             pos += 2 + elen;
//         }

//         // 每10秒打印统计信息
//         TickType_t now = xTaskGetTickCount();
//         if (now - stats_timer >= pdMS_TO_TICKS(10000)) {
//             ESP_LOGI(TAG, "Stats: %lu total, %lu Remote ID packets in 10s", 
//                 (unsigned long)total_packets, (unsigned long)valid_packets);
//             total_packets = valid_packets = 0;
//             stats_timer = now;
//         }
//     }
// }

// void app_main(void) {
//     ESP_LOGI(TAG, "Starting ESP32 UAV Remote ID Sniffer...");
//     ESP_LOGI(TAG, "Based on GB 42590 & ASTM F3411-19 Standards");
    
//     // 初始化
//     ESP_ERROR_CHECK(nvs_flash_init());
//     ESP_ERROR_CHECK(esp_netif_init());
//     ESP_ERROR_CHECK(esp_event_loop_create_default());

//     // 初始化WiFi
//     wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
//     ESP_ERROR_CHECK(esp_wifi_init(&cfg));
//     ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
//     ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL));
//     ESP_ERROR_CHECK(esp_wifi_start());

//     // 创建队列
//     pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
//     if (!pkt_queue) {
//         ESP_LOGE(TAG, "Failed to create packet queue");
//         return;
//     }

//     // 设置混杂模式
//     ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
//     ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));
    
//     wifi_promiscuous_filter_t filter = {
//         .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT
//     };
//     ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

//     // 启动任务
//     xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
//     xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
    
//     ESP_LOGI(TAG, "Sniffer started, looking for OUI FA:0B:BC, Type 0x0D");
// }





#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>
#include "esp_wifi_types.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"

static const char *TAG = "uav_sniffer";
static QueueHandle_t pkt_queue;

#define MAX_PKT_SIZE           512
#define MIN_PRINT_INTERVAL     pdMS_TO_TICKS(100)

// DJI Vendor IE标识
#define DJI_OUI_0              0xFA
#define DJI_OUI_1              0x0B  
#define DJI_OUI_2              0xBC
#define DJI_VENDOR_TYPE        0x0D

typedef struct {
    uint16_t             len;
    wifi_pkt_rx_ctrl_t   rx_ctrl;
    uint8_t              payload[MAX_PKT_SIZE];
} pkt_item_t;

// Promiscuous回调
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

// 信道跳转任务
static void channel_hop_task(void *pv) {
    const int chs[] = {1, 6, 11};
    int idx = 0;
    while (1) {
        esp_wifi_set_channel(chs[idx], WIFI_SECOND_CHAN_NONE);
        vTaskDelay(pdMS_TO_TICKS(400));
        idx = (idx + 1) % 3;
    }
}

// 打印完整beacon数据的函数
static void print_beacon_data(const uint8_t *data, int len) {
    ESP_LOGI(TAG, "Complete Beacon Frame Data (%d bytes):", len);
    
    // 每行打印16字节，格式化为十六进制
    for (int i = 0; i < len; i += 16) {
        char hex_line[64] = {0};
        char ascii_line[17] = {0};
        int line_len = 0;
        
        // 构建十六进制部分
        for (int j = 0; j < 16 && (i + j) < len; j++) {
            uint8_t byte = data[i + j];
            sprintf(hex_line + j * 3, "%02X ", byte);
            // 构建ASCII部分（可打印字符显示，不可打印显示为'.'）
            ascii_line[j] = (byte >= 32 && byte <= 126) ? byte : '.';
            line_len++;
        }
        
        // 补齐空格到固定宽度
        for (int k = line_len; k < 16; k++) {
            strcat(hex_line, "   ");
        }
        
        ESP_LOGI(TAG, "%04X: %s| %s", i, hex_line, ascii_line);
    }
}

// 解析Basic ID Block
static void parse_basic_id(const uint8_t *data, int block_num) {
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;
    
    uint8_t id_ua_type = data[1];
    uint8_t id_type = (id_ua_type >> 4) & 0x0F;
    uint8_t ua_type = id_ua_type & 0x0F;
    
    // 解析UAS ID (20字节)
    char uas_id[21] = {0};
    memcpy(uas_id, data + 2, 20);
    
    // 去除末尾的0x00填充
    for (int i = 19; i >= 0; i--) {
        if (uas_id[i] == 0) {
            uas_id[i] = 0;
        } else {
            break;
        }
    }
    
    const char *id_type_str[] = {"None", "Serial Number", "CAA Registration ID", 
                                "UTM ID", "Specific Session ID", "Reserved5", "Reserved6", 
                                "Reserved7", "Reserved8", "Reserved9", "Reserved10", 
                                "Reserved11", "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
    const char *ua_type_str[] = {"None", "Aeroplane", "Multirotor", "Helicopter", 
                                 "Gyroplane", "Reserved5", "Reserved6", "Reserved7", 
                                 "Reserved8", "Reserved9", "Reserved10", "Reserved11", 
                                 "Reserved12", "Reserved13", "Reserved14", "Reserved15"};
    
    ESP_LOGI(TAG, "Basic ID Block:");
    ESP_LOGI(TAG, "  Message Type: %d (Basic ID), Version: %d", msg_type, version);
    ESP_LOGI(TAG, "  ID Type: %d (%s)", id_type, id_type_str[id_type]);
    ESP_LOGI(TAG, "  UA Type: %d (%s)", ua_type, ua_type_str[ua_type]);
    ESP_LOGI(TAG, "  UAS ID: %s", strlen(uas_id) > 0 ? uas_id : "<empty>");
}

// 解析Location/Vector Block
static void parse_location(const uint8_t *data, int block_num) {
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;
    
    uint8_t status = data[1];
    uint8_t op_status = (status >> 4) & 0x0F;
    bool height_type = (status & 0x04) != 0;
    bool ew_direction = (status & 0x02) != 0;
    bool speed_mult = (status & 0x01) != 0;
    
    uint8_t direction = data[2];
    uint8_t ground_speed = data[3];
    int8_t vertical_speed = (int8_t)data[4];
    
    // 解析坐标 (小端序)
    int32_t lat = data[5] | (data[6] << 8) | (data[7] << 16) | (data[8] << 24);
    int32_t lon = data[9] | (data[10] << 8) | (data[11] << 16) | (data[12] << 24);
    
    // 解析高度 (小端序)
    uint16_t pressure_alt = data[13] | (data[14] << 8);
    uint16_t geodetic_alt = data[15] | (data[16] << 8);
    uint16_t height = data[17] | (data[18] << 8);
    
    uint8_t accuracy = data[19];
    uint8_t h_accuracy = accuracy & 0x0F;
    uint8_t v_accuracy = (accuracy >> 4) & 0x0F;
    
    uint16_t timestamp = data[21] | (data[22] << 8);
    
    const char *status_names[] = {"Undeclared", "Ground", "Airborne", "Emergency"};
    
    float speed_factor = speed_mult ? 0.75f : 0.25f;
    
    ESP_LOGI(TAG, "Location/Vector Block:");
    ESP_LOGI(TAG, "  Message Type: %d (Location), Version: %d", msg_type, version);
    ESP_LOGI(TAG, "  Status: %s", op_status < 4 ? status_names[op_status] : "Unknown");
    ESP_LOGI(TAG, "  Direction: %d°", direction);
    ESP_LOGI(TAG, "  Ground Speed: %.2f m/s", ground_speed * speed_factor);
    ESP_LOGI(TAG, "  Vertical Speed: %.1f m/s", vertical_speed * 0.5f);
    ESP_LOGI(TAG, "  Latitude: %.7f°", lat / 10000000.0);
    ESP_LOGI(TAG, "  Longitude: %.7f°", lon / 10000000.0);
    ESP_LOGI(TAG, "  Pressure Altitude: %.1f m", (pressure_alt * 0.5f) - 1000.0f);
    ESP_LOGI(TAG, "  Geodetic Altitude: %.1f m", (geodetic_alt * 0.5f) - 1000.0f);
    ESP_LOGI(TAG, "  Height: %.1f m (%s)", (height * 0.5f) - 1000.0f, height_type ? "AGL" : "HAE");
    ESP_LOGI(TAG, "  Timestamp: %.1f s", timestamp * 0.1f);
}

// 解析System Block
static void parse_system(const uint8_t *data, int block_num) {
    uint8_t header = data[0];
    uint8_t msg_type = (header >> 4) & 0x0F;
    uint8_t version = header & 0x0F;
    
    uint8_t flags = data[1];
    uint8_t op_loc_type = flags & 0x03;
    
    // 操作员位置 (小端序)
    int32_t op_lat = data[2] | (data[3] << 8) | (data[4] << 16) | (data[5] << 24);
    int32_t op_lon = data[6] | (data[7] << 8) | (data[8] << 16) | (data[9] << 24);
    
    uint16_t area_count = data[10] | (data[11] << 8);
    uint8_t area_radius = data[12];
    uint16_t area_ceiling = data[13] | (data[14] << 8);
    uint16_t area_floor = data[15] | (data[16] << 8);
    
    const char *op_loc_str[] = {"Take-Off", "Live GNSS", "Fixed", "Reserved"};
    
    ESP_LOGI(TAG, "System Block:");
    ESP_LOGI(TAG, "  Message Type: %d (System), Version: %d", msg_type, version);
    ESP_LOGI(TAG, "  Operator Location Type: %s", op_loc_type < 4 ? op_loc_str[op_loc_type] : "Unknown");
    ESP_LOGI(TAG, "  Operator Latitude: %.7f°", op_lat / 10000000.0);
    ESP_LOGI(TAG, "  Operator Longitude: %.7f°", op_lon / 10000000.0);
    ESP_LOGI(TAG, "  Area Count: %d", area_count);
    ESP_LOGI(TAG, "  Area Radius: %d m", area_radius * 10);
    ESP_LOGI(TAG, "  Area Ceiling: %.1f m", (area_ceiling * 0.5f) - 1000.0f);
    ESP_LOGI(TAG, "  Area Floor: %.1f m", (area_floor * 0.5f) - 1000.0f);
}

// 解析未知Block类型
static void parse_unknown_block(const uint8_t *data, int block_num, uint8_t msg_type) {
    char hex_str[76] = {0};
    for (int i = 0; i < 25 && i < 25; i++) {
        sprintf(hex_str + i*3, "%02X ", data[i]);
    }
    ESP_LOGI(TAG, "Unknown Block (Type %d):", msg_type);
    ESP_LOGI(TAG, "  Raw Data: %s", hex_str);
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

        // 检查是否为Beacon帧
        if (len < 36 || (p[0] & 0xFC) != 0x80) {
            continue;
        }

        // 查找DJI Vendor IE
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
                    
                    // 打印完整的beacon数据
                    print_beacon_data(p, len);
                    
                    // 提取SSID
                    char ssid[33] = {0};
                    char mac_str[18];
                    int ssid_pos = 36;
                    
                    while (ssid_pos + 2 < len) {
                        uint8_t ssid_eid = p[ssid_pos], ssid_elen = p[ssid_pos + 1];
                        if (ssid_pos + 2 + ssid_elen > len) break;
                        if (ssid_eid == 0) {
                            int copy_len = (ssid_elen < 32) ? ssid_elen : 32;
                            memcpy(ssid, p + ssid_pos + 2, copy_len);
                            ssid[copy_len] = 0;
                            break;
                        }
                        ssid_pos += 2 + ssid_elen;
                    }
                    
                    snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
                        p[10], p[11], p[12], p[13], p[14], p[15]);
                    
                    uint8_t counter = data[4];
                    uint8_t msg_size = data[6];
                    uint8_t msg_count = data[7];
                    
                    // 简化输出格式
                    ESP_LOGI(TAG, "==================== UAV Remote ID Detected ====================");
                    ESP_LOGI(TAG, "Channel: %d | RSSI: %d dBm | SSID: %s", 
                             item.rx_ctrl.channel, item.rx_ctrl.rssi, 
                             strlen(ssid) ? ssid : "<hidden>");
                    ESP_LOGI(TAG, "Source MAC: %s | Counter: %d | Messages: %d", 
                             mac_str, counter, msg_count);
                    ESP_LOGI(TAG, "----------------------------------------------------------------");
                    
                    if (msg_size != 25) {
                        ESP_LOGW(TAG, "Warning: Non-standard message size %d", msg_size);
                        break;
                    }
                    
                    if (elen < 8 + msg_size * msg_count) {
                        ESP_LOGW(TAG, "Warning: IE too short for %d messages", msg_count);
                        break;
                    }
                    
                    // 解析每个25字节消息块
                    const uint8_t *block_data = data + 8;
                    for (int i = 0; i < msg_count; i++) {
                        uint8_t header = block_data[0];
                        uint8_t msg_type = (header >> 4) & 0x0F;
                        
                        switch (msg_type) {
                            case 0:  // Basic ID
                                parse_basic_id(block_data, i);
                                break;
                            case 1:  // Location/Vector
                                parse_location(block_data, i);
                                break;
                            case 4:  // System
                                parse_system(block_data, i);
                                break;
                            default:
                                parse_unknown_block(block_data, i, msg_type);
                                break;
                        }
                        
                        if (i < msg_count - 1) {
                            ESP_LOGI(TAG, "");  // 空行分隔
                        }
                        
                        block_data += msg_size;
                    }
                    
                    ESP_LOGI(TAG, "================================================================");
                    ESP_LOGI(TAG, "");
                    break;
                }
            }
            
            pos += 2 + elen;
        }

        // 每10秒打印统计信息
        TickType_t now = xTaskGetTickCount();
        if (now - stats_timer >= pdMS_TO_TICKS(10000)) {
            ESP_LOGI(TAG, "Stats: %lu total, %lu Remote ID packets in 10s", 
                (unsigned long)total_packets, (unsigned long)valid_packets);
            total_packets = valid_packets = 0;
            stats_timer = now;
        }
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Starting ESP32 UAV Remote ID Sniffer...");
    ESP_LOGI(TAG, "Based on GB 42590 & ASTM F3411-19 Standards");
    
    // 初始化
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // 初始化WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL));
    ESP_ERROR_CHECK(esp_wifi_start());

    // 创建队列
    pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
    if (!pkt_queue) {
        ESP_LOGE(TAG, "Failed to create packet queue");
        return;
    }

    // 设置混杂模式
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));
    
    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT
    };
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

    // 启动任务
    xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
    xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "Sniffer started, looking for OUI FA:0B:BC, Type 0x0D");
}