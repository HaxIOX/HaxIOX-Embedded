#include "wifi_sniffer.h"
// DJI Vendor IE Identifier
#define DJI_OUI_0 0xFA
#define DJI_OUI_1 0x0B
#define DJI_OUI_2 0xBC
#define DJI_VENDOR_TYPE 0x0D

// typedef struct {
//     uint16_t len;
//     wifi_pkt_rx_ctrl_t rx_ctrl;
//     uint8_t payload[MAX_PKT_SIZE];
// } pkt_item_t;

// Promiscuous callback
void sniffer_cb(void *buf, wifi_promiscuous_pkt_type_t type)
{
    if (type != WIFI_PKT_MGMT)
        return;

    const wifi_promiscuous_pkt_t *pkt = buf;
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
void channel_hop_task(void *pv)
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

void sniffer_task(void *pv)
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
                        goto cleanup_wifi_json;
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
                        // Decide if you want to skip processing blocks or try anyway
                        goto cleanup_wifi_json;
                    }

                    if (elen < 8 + msg_size * msg_count)
                    {
                        ESP_LOGW(TAG, "Warning: IE too short for %d messages. Expected %d bytes, got %d.",
                                 msg_count, 8 + msg_size * msg_count, elen);
                        cJSON_AddStringToObject(root, "warning", "IE too short for messages");
                        goto cleanup_wifi_json;
                    }

                    cJSON *blocks_array = cJSON_CreateArray();
                    if (blocks_array == NULL)
                    {
                        ESP_LOGE(TAG, "Failed to create cJSON array for blocks.");
                        goto cleanup_wifi_json;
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
                    if (json_string == NULL)
                    {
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
                    if (root != NULL)
                    {
                        cJSON_Delete(root); // Free the cJSON object and all its children
                    }
                    break; // Processed one DJI IE, move to next Wi-Fi packet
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
