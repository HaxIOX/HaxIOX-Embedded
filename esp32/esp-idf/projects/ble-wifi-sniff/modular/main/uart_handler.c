#include "uart_handler.h"
// Helper to append formatted strings to a cJSON array
void add_json_block_common(cJSON *parent_array, const uint8_t *data, const char *block_name, uint8_t msg_type, uint8_t version) {
    cJSON *block_obj = cJSON_CreateObject();
    if (block_obj == NULL) return;
    cJSON_AddStringToObject(block_obj, "block_type", block_name);
    cJSON_AddNumberToObject(block_obj, "message_type", msg_type);
    cJSON_AddNumberToObject(block_obj, "version", version);
    cJSON_AddItemToArray(parent_array, block_obj);
}

// Parse Basic ID Block and add to JSON
// MODIFIED FUNCTION
void parse_basic_id_and_add_json(cJSON *blocks_array, const uint8_t *data) {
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


void parse_location_and_add_json(cJSON *blocks_array, const uint8_t *data) {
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
void parse_system_and_add_json(cJSON *blocks_array, const uint8_t *data) {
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
void parse_unknown_block_and_add_json(cJSON *blocks_array, const uint8_t *data, uint8_t msg_type) {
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

// --- UART Data Processing and Forwarding ---
// static QueueHandle_t uart2_queue;
// static char uart2_line_buffer[LINE_BUF_SIZE];
// static int uart2_line_buffer_idx = 0;

void process_and_forward_uart_data(const char *data_line) {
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

// --- UART Initialization ---
void init_uart(void) {
    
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