#include "eg800k.h"

static const char *TAG = "EG800K";
static SemaphoreHandle_t eg800k_mutex = NULL; // [新增] 定义互斥锁句柄
static gnss_data_t current_gnss = {0};        // 当前GNSS数据
static bool mqtt_connected = false;           // MQTT连接状态
QueueHandle_t eg800k_parse_queue = NULL;
static TaskHandle_t parse_task_handle = NULL;
static volatile eg800k_init_state_t s_init_state = STATE_IDLE;
static SemaphoreHandle_t s_init_done_semaphore = NULL;
void eg800k_power_on(void)
{
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << EG800K_PWR_PIN),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(EG800K_PWR_PIN, 1);
    ESP_LOGI(TAG, "EG800K start");
    vTaskDelay(5000 / portTICK_PERIOD_MS); // 等待模块启动
}

static void send_at_command(const char *command)
{
    if (command == NULL)
        return;

    ESP_LOGI(TAG, "Send AT: %s", command);
    uart_write_bytes(EG800K_UART_NUM, command, strlen(command));
    vTaskDelay(1000 / portTICK_PERIOD_MS); // 等待响应
}

// 改进的MQTT消息解析函数
esp_err_t extract_mqtt_json(const char *mqtt_response, char *json_output, size_t max_len)
{
    if (!mqtt_response || !json_output || max_len == 0)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // 1. 查找JSON的开始标记 '{'
    char *json_start = strchr(mqtt_response, '{');
    if (json_start == NULL)
    {
        ESP_LOGE(TAG, "未能在响应中找到JSON开始标记 '{'");
        return ESP_FAIL;
    }

    // 2. 查找JSON的结束标记 '}'
    // 使用 strrchr 确保找到的是最后一个 '}'，以应对JSON内容中可能包含 '}' 字符的边缘情况
    char *json_end = strrchr(json_start, '}');
    if (json_end == NULL)
    {
        ESP_LOGE(TAG, "未能在响应中找到JSON结束标记 '}'");
        return ESP_FAIL;
    }

    // 3. 计算JSON的实际长度
    size_t json_len = (json_end - json_start) + 1;

    // 4. 检查缓冲区大小是否足够
    if (json_len >= max_len)
    {
        ESP_LOGE(TAG, "JSON数据过长 (需要 %d, 缓冲区只有 %d)", json_len + 1, max_len);
        return ESP_FAIL;
    }

    // 5. 复制JSON字符串并添加字符串结束符
    strncpy(json_output, json_start, json_len);
    json_output[json_len] = '\0';

    ESP_LOGI(TAG, "成功提取JSON，长度: %d", json_len);
    return ESP_OK;
}
void eg800k_init(void)
{
    eg800k_power_on();
    if (eg800k_mutex == NULL)
    {
        eg800k_mutex = xSemaphoreCreateMutex();
    }
    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(EG800K_UART_NUM, EG800K_RX_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(EG800K_UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(EG800K_UART_NUM, EG800K_TXD_PIN, EG800K_RXD_PIN,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 启动UART接收任务
    eg800k_parse_queue = xQueueCreate(15, sizeof(uart_rx_message_t)); // 增加队列大小
    if (eg800k_parse_queue == NULL)
    {
        ESP_LOGE(TAG, "创建解析队列失败");
        return;
    }

    vTaskDelay(3000 / portTICK_PERIOD_MS);

    // 创建信号量用于等待初始化完成
    s_init_done_semaphore = xSemaphoreCreateBinary();

    // 启动解析任务（增加堆栈大小）
    xTaskCreate(eg800k_parse_task, "eg800k_parse", 16248, NULL, 2, &parse_task_handle);

    // 延迟确保解析任务启动
    vTaskDelay(pdMS_TO_TICKS(500));
    xTaskCreate(eg800k_uart_rx_task, "eg800k_rx_uart", 8192 * 2, NULL, 3, NULL);

    // 启动状态机
    s_init_state = STATE_START;

    // 等待状态机发出完成信号
    ESP_LOGI(TAG, "等待EG800K模块初始化...");
    if (xSemaphoreTake(s_init_done_semaphore, pdMS_TO_TICKS(60000)) == pdTRUE)
    {
        if (s_init_state == STATE_IDLE)
        {
            ESP_LOGI(TAG, "EG800K初始化成功！");
        }
        else
        {
            ESP_LOGE(TAG, "EG800K初始化失败，最终状态: %d", s_init_state);
        }
    }
    else
    {
        ESP_LOGE(TAG, "EG800K初始化超时！");
        s_init_state = STATE_ERROR;
    }

    mqtt_connected = true; // 简化处理，假设连接成功

    ESP_LOGI(TAG, "EG800K初始化完成");
}

// UART接收任务
static void process_complete_message(const char *message)
{
    uart_rx_message_t rx_msg;

    // 状态机响应处理
    if (s_init_state == STATE_WAIT_AT_OK && strstr(message, "OK"))
        s_init_state = STATE_SEND_CPIN;
    else if (s_init_state == STATE_WAIT_CPIN_OK && strstr(message, "OK"))
        s_init_state = STATE_SEND_CREG;
    else if (s_init_state == STATE_WAIT_CREG_OK && (strstr(message, "+CREG: 0,1") || strstr(message, "+CREG: 0,5")))
        s_init_state = STATE_SEND_GPS_ON;
    else if (s_init_state == STATE_WAIT_GPS_ON_OK && strstr(message, "OK"))
        s_init_state = STATE_SEND_MQTT_VER;
    else if (s_init_state == STATE_WAIT_MQTT_VER_OK && strstr(message, "OK"))
        s_init_state = STATE_SEND_MQTT_OPEN;
    else if (s_init_state == STATE_WAIT_MQTT_OPEN_OK && strstr(message, "+QMTOPEN: 0,0"))
        s_init_state = STATE_SEND_MQTT_CONN;
    else if (s_init_state == STATE_WAIT_MQTT_CONN_OK && strstr(message, "+QMTCONN: 0,0,0"))
    {
        ESP_LOGI(TAG, "MQTT服务器连接成功，准备订阅主题...");
        s_init_state = STATE_SEND_SUB;
    }
    else if (s_init_state == STATE_WAIT_SUB_OK && strstr(message, "+QMTSUB: 0,1,0"))
    {
        ESP_LOGI(TAG, "MQTT主题订阅成功！");
        s_init_state = STATE_DONE;
    }
    else if (s_init_state > STATE_START && s_init_state < STATE_DONE && strstr(message, "ERROR"))
    {
        s_init_state = STATE_ERROR;
        xSemaphoreGive(s_init_done_semaphore);
    }

    // 处理正常业务数据
    else if (s_init_state == STATE_IDLE)
    {
        if (strstr(message, "+QMTRECV:") != NULL ||
            strstr(message, "+QGPSLOC:") != NULL ||
            strstr(message, "+CCLK:") != NULL ||
            strstr(message, "+QMTOPEN:") != NULL ||
            strstr(message, "+QMTDISC:") != NULL||
            strstr(message, "+CME ERROR") != NULL)
            {
                memset(&rx_msg, 0, sizeof(rx_msg));
                strncpy(rx_msg.data, message, EG800K_RX_BUF_SIZE - 1);
                rx_msg.len = strlen(message);

                if (xQueueSend(eg800k_parse_queue, &rx_msg, pdMS_TO_TICKS(1000)) != pdTRUE)
                {
                    ESP_LOGW(TAG, "解析队列已满，丢弃数据");
                }
                else
                {
                    ESP_LOGD(TAG, "数据已转发到解析任务");
                }
            }

        if (strstr(message, "+QMTOPEN: 0,0") != NULL)
        {
            mqtt_connected = true;
            ESP_LOGI(TAG, "MQTT连接成功");
        }
        else if (strstr(message, "+QMTDISC: 0,0") != NULL)
        {
            mqtt_connected = false;
            ESP_LOGI(TAG, "MQTT连接断开");
        }
    }
}

void eg800k_parse_task(void *pvParameters)
{
    uart_rx_message_t rx_msg;
    char json_buffer[EG800K_RX_BUF_SIZE]; // 增加缓冲区

    ESP_LOGI(TAG, "EG800K解析任务启动");
    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1)
    {
        if (xQueueReceive(eg800k_parse_queue, &rx_msg, portMAX_DELAY) == pdTRUE)
        {
            // ESP_LOGI(TAG, "解析任务收到数据，长度: %d", rx_msg.len);

            // 处理配置消息
            if (strstr(rx_msg.data, "+QMTRECV:") != NULL &&
                strstr(rx_msg.data, "/terminals/T001/config/set") != NULL)
            {
                // ESP_LOGI(TAG, "========== 配置消息处理开始 ==========");
                // ESP_LOGI(TAG, "原始MQTT消息: %s", rx_msg.data);

                // 使用改进的JSON提取函数
                if (extract_mqtt_json(rx_msg.data, json_buffer, sizeof(json_buffer)) == ESP_OK)
                {
                    // ESP_LOGI(TAG, "提取的JSON: %s", json_buffer);

                    // 验证JSON格式
                    cJSON *test_json = cJSON_Parse(json_buffer);
                    if (test_json != NULL)
                    {
                        ESP_LOGI(TAG, "JSON格式验证通过");
                        cJSON_Delete(test_json);

                        // 延迟确保系统稳定
                        vTaskDelay(pdMS_TO_TICKS(50));

                        // 解析配置
                        if (config_manager_parse_json(json_buffer) == ESP_OK)
                        {
                            ESP_LOGI(TAG, "✓ 配置解析成功");
                            config_manager_print_config();
                            alert_manager_start();
                        }
                        else
                        {
                            ESP_LOGW(TAG, "✗ 配置解析失败");
                        }
                    }
                    else
                    {
                        ESP_LOGE(TAG, "JSON格式验证失败");
                        const char *error_ptr = cJSON_GetErrorPtr();
                        if (error_ptr)
                        {
                            ESP_LOGE(TAG, "JSON错误: %s", error_ptr);
                        }
                    }
                }
                else
                {
                    ESP_LOGE(TAG, "JSON提取失败");
                }

                ESP_LOGI(TAG, "========== 配置消息处理结束 ==========");
            }
            // 处理其他MQTT消息
            else if (strstr(rx_msg.data, "+QMTRECV:") != NULL)
            {
                ESP_LOGI(TAG, "处理普通MQTT消息");

                if (extract_mqtt_json(rx_msg.data, json_buffer, sizeof(json_buffer)) == ESP_OK)
                {
                    // 解析命令
                    command_message_t cmd = parse_json_command(json_buffer, strlen(json_buffer));

                    if (cmd.id != CMD_ID_UNKNOWN)
                    {
                        app_event_t event = {
                            .type = EVENT_TYPE_MQTT_COMMAND,
                            .payload.mqtt_cmd = cmd};

                        if (xQueueSend(command_queue, &event, pdMS_TO_TICKS(100)) == pdTRUE)
                        {
                            ESP_LOGI(TAG, "命令已转发到处理队列");
                        }
                        else
                        {
                            ESP_LOGW(TAG, "命令队列已满");
                        }
                    }
                }
            }
            // 处理GPS数据
            else if (strstr(rx_msg.data, "+QGPSLOC:") != NULL)
            {
                ESP_LOGI(TAG, "处理GPS数据");
                char *gps_line = strstr(rx_msg.data, "+QGPSLOC:");
                if (gps_line != NULL)
                {
                    float lat = 0.0, lon = 0.0, alt = 0.0;
                    int nsat = 0, fix_status = 0; // 新增: 用于存储定位状态
                    char time_str[32];

                    // 修正后的sscanf格式字符串，用于正确解析和跳过字段
                    int parsed_count = sscanf(gps_line, "+QGPSLOC: %[^,],%f,%f,%*[^,],%f,%d,%*[^,],%*[^,],%*[^,],%*[^,],%d",
                                              time_str, &lat, &lon, &alt, &fix_status, &nsat);

                    // 检查是否成功解析了所有必需的字段
                    if (parsed_count >= 5) // 至少要解析出 time, lat, lon, alt, fix_status
                    {
                        current_gnss.latitude = lat;
                        current_gnss.longitude = lon;
                        current_gnss.altitude = alt;
                        current_gnss.satellites = nsat;
                        strncpy(current_gnss.timestamp, time_str, sizeof(current_gnss.timestamp) - 1);

                        // 关键修正：基于 fix_status 判断定位是否有效
                        current_gnss.is_valid = (fix_status == 2 || fix_status == 3);

                        ESP_LOGI(TAG, "GPS更新: Lat=%.6f, Lon=%.6f, Fix=%d, Valid=%s",
                                 lat, lon, fix_status, current_gnss.is_valid ? "是" : "否");

                        // 仅在定位有效时发送事件
                        if (alert_queue != NULL && current_gnss.is_valid)
                        {
                            alert_event_t gps_event = {
                                .type = ALERT_EVENT_GPS_UPDATE,
                                .payload.gps_data = {
                                    .latitude = current_gnss.latitude,
                                    .longitude = current_gnss.longitude,
                                    .is_valid = current_gnss.is_valid}};
                            xQueueSend(alert_queue, &gps_event, 0);
                        }
                    }
                    else
                    {
                        ESP_LOGW(TAG, "GPS数据解析失败，解析字段数: %d", parsed_count);
                    }
                }
            }

            else if (strstr(rx_msg.data, "+CME ERROR: 516") != NULL)
            {
                // 新增：處理GPS定位失敗的錯誤
                ESP_LOGW(TAG, "檢測到GPS定位失敗 (CME ERROR: 516)，發送無效GPS事件");

                // 將當前GPS資料標記為無效
                current_gnss.is_valid = false;
                current_gnss.latitude = 0.0f;
                current_gnss.longitude = 0.0f;

                // 建立一個 "無效" 的GPS事件並發送到警報佇列
                alert_event_t gps_event = {
                    .type = ALERT_EVENT_GPS_UPDATE,
                    .payload.gps_data = {
                        .latitude = 0.0f,
                        .longitude = 0.0f,
                        .is_valid = false}};

                if (alert_queue != NULL)
                {
                    xQueueSend(alert_queue, &gps_event, 0);
                }
            }

            // 处理时间响应
            else if (strstr(rx_msg.data, "+CCLK:") != NULL)
            {
                ESP_LOGI(TAG, "处理时间同步");
                if (parse_cclk_response(rx_msg.data) == ESP_OK)
                {
                    ESP_LOGI(TAG, "时间同步成功");
                }
            }
        }
    }
    // 让出CPU
    // vTaskDelay(pdMS_TO_TICKS(10));
}
void eg800k_uart_rx_task(void *pvParameters)
{
    // 静态缓冲区，用于拼接多次读取的数据
    static char uart_buffer[EG800K_RX_BUF_SIZE * 2];
    static int buffer_len = 0;

    uint8_t *temp_data = malloc(EG800K_RX_BUF_SIZE);

    while (1)
    {
        switch (s_init_state)
        {
        case STATE_START:
            vTaskDelay(pdMS_TO_TICKS(3000));
            s_init_state = STATE_SEND_AT;
            break;
        case STATE_SEND_AT:
            send_at_command("AT\r\n");
            s_init_state = STATE_WAIT_AT_OK;
            break;
        case STATE_SEND_CPIN:
            send_at_command("AT+CPIN?\r\n");
            s_init_state = STATE_WAIT_CPIN_OK;
            break;
        case STATE_SEND_CREG:
            send_at_command("AT+CREG?\r\n");
            s_init_state = STATE_WAIT_CREG_OK;
            break;
        case STATE_SEND_GPS_ON:
            send_at_command("AT+QGPS=1\r\n");
            s_init_state = STATE_WAIT_GPS_ON_OK;
            break;
        case STATE_SEND_MQTT_VER:
            send_at_command("AT+QMTCFG=\"version\",0,4\r\n");
            s_init_state = STATE_WAIT_MQTT_VER_OK;
            break;
        case STATE_SEND_MQTT_OPEN:
            send_at_command("AT+QMTOPEN=0,\"23.133.52.56\",1883\r\n");
            s_init_state = STATE_WAIT_MQTT_OPEN_OK;
            break;
        case STATE_SEND_MQTT_CONN:
            send_at_command("AT+QMTCONN=0,\"eg800k_device\",\"4g\",\"1234\"\r\n");
            s_init_state = STATE_WAIT_MQTT_CONN_OK;
            break;
        case STATE_SEND_SUB:
            send_at_command("AT+QMTSUB=0,1,\"/topic/qos0\",1\r\n");
            send_at_command("AT+QMTSUB=0,1,\"/sensor/gm502b\",1\r\n");
            send_at_command("AT+QMTSUB=0,1,\"/sensor/imu\",1\r\n");
            send_at_command("AT+QMTSUB=0,1,\"/terminals/T001/config/set\",1\r\n");
            s_init_state = STATE_WAIT_SUB_OK;
            break;
        case STATE_DONE:
            mqtt_connected = true;
            xSemaphoreGive(s_init_done_semaphore);
            s_init_state = STATE_IDLE;
            break;
        default:
            break;
        }

        // 1. 从UART读取任何可用的数据
        int len = uart_read_bytes(EG800K_UART_NUM, temp_data, EG800K_RX_BUF_SIZE - 1, pdMS_TO_TICKS(200));

        if (len > 0)
        {
            // 2. 将新数据追加到静态缓冲区
            if (buffer_len + len < sizeof(uart_buffer))
            {
                memcpy(uart_buffer + buffer_len, temp_data, len);
                buffer_len += len;
                uart_buffer[buffer_len] = '\0'; // 确保字符串结束
            }
            else
            {
                ESP_LOGE(TAG, "UART缓冲区溢出，清空缓冲区");
                buffer_len = 0;
            }
        }

        // 3. 在缓冲区中循环查找完整的消息并处理
        int processed_len = 0;
        while (processed_len < buffer_len)
        {
            char *start_of_buffer = uart_buffer + processed_len;
            int remaining_len = buffer_len - processed_len;
            char *message_end = NULL;
            int message_len = 0;

            // 查找消息结束符
            if (strncmp(start_of_buffer, "+QMTRECV:", 9) == 0)
            {
                // 对于JSON消息，通过花括号匹配来确认完整性
                char *json_start = strchr(start_of_buffer, '{');
                if (json_start)
                {
                    int brace_count = 0;
                    bool in_string = false;
                    for (char *p = json_start; p < start_of_buffer + remaining_len; ++p)
                    {
                        if (*p == '"')
                            in_string = !in_string;
                        if (!in_string)
                        {
                            if (*p == '{')
                                brace_count++;
                            else if (*p == '}')
                                brace_count--;
                        }
                        if (brace_count == 0 && p > json_start)
                        {
                            // JSON部分结束，寻找整个AT指令的结尾 \r\n
                            message_end = strstr(p, "\r\n");
                            if (message_end)
                                message_end += 2; // 包含\r\n
                            break;
                        }
                    }
                }
            }
            else
            {
                // 对于其他简单消息，直接查找 \r\n
                message_end = strstr(start_of_buffer, "\r\n");
                if (message_end)
                    message_end += 2;
            }

            if (message_end)
            {
                // 找到了一条完整的消息
                message_len = message_end - start_of_buffer;
                char message_buffer[message_len + 1];
                memcpy(message_buffer, start_of_buffer, message_len);
                message_buffer[message_len] = '\0';

                ESP_LOGI(TAG, "Recv (buffered): %s", message_buffer);
                process_complete_message(message_buffer); // 处理这条消息

                processed_len += message_len;
            }
            else
            {
                // 缓冲区中没有完整的消息了，退出循环，等待下一次UART读取
                break;
            }
        }

        // 4. 从缓冲区移除已处理的数据
        if (processed_len > 0)
        {
            buffer_len -= processed_len;
            memmove(uart_buffer, uart_buffer + processed_len, buffer_len);
            uart_buffer[buffer_len] = '\0';
        }
    }
    free(temp_data);
}
// MQTT发布功能
esp_err_t eg800k_mqtt_publish(const char *topic, const char *data)
{
    if (!mqtt_connected || topic == NULL || data == NULL)
    {
        ESP_LOGE(TAG, "MQTT未连接或参数无效");
        return ESP_FAIL;
    }

    // 1. 获取互斥锁，保护整个发布流程
    if (xSemaphoreTake(eg800k_mutex, pdMS_TO_TICKS(5000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "发布MQTT时获取互斥锁超时");
        return ESP_FAIL;
    }

    char at_command[512];
    int data_len = strlen(data);

    // 2. 构建并发送指令头
    snprintf(at_command, sizeof(at_command),
             "AT+QMTPUBEX=0,0,0,0,\"%s\",%d\r\n", topic, data_len);
    uart_write_bytes(EG800K_UART_NUM, at_command, strlen(at_command));

    // 简单的延时，等待模块返回 '>'
    // 更健壮的方式是轮询UART接收，但延时在此场景下通常可行
    vTaskDelay(pdMS_TO_TICKS(200));

    // 3. 发送数据载荷
    uart_write_bytes(EG800K_UART_NUM, data, data_len);
    uart_write_bytes(EG800K_UART_NUM, "\r\n", 2);

    ESP_LOGI(TAG, "通过EG800K发布MQTT: 主题=[%s], 数据=[%s]", topic, data);

    // 4. 释放互斥锁
    xSemaphoreGive(eg800k_mutex);

    // 注意：这个简化方案没有等待最终的 "OK" 和 "+QMTPUBEX"，
    // 但通过锁机制避免了指令交叉。这通常足以解决竞态条件。
    // 一个完全健壮的方案需要引入任务通知机制来等待最终响应，会复杂得多。

    return ESP_OK;
}
esp_err_t eg800k_mqtt_subscribe(const char *topic)
{
    if (!mqtt_connected || topic == NULL)
    {
        ESP_LOGE(TAG, "MQTT未连接或主题无效");
        return ESP_FAIL;
    }

    char at_command[128];
    snprintf(at_command, sizeof(at_command),
             "AT+QMTSUB=0,1,\"%s\",1\r\n", topic);

    send_at_command(at_command);
    ESP_LOGI(TAG, "订阅MQTT主题: %s", topic);
    return ESP_OK;
}

esp_err_t eg800k_get_gnss_data(gnss_data_t *gnss_data)
{
    if (gnss_data == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    send_at_command("AT+QGPSLOC=0\r\n");
    vTaskDelay(200 / portTICK_PERIOD_MS);

    // 返回当前GPS数据
    *gnss_data = current_gnss;

    ESP_LOGI(TAG, "获取GPS数据: 有效=%s, 纬度=%.6f, 经度=%.6f",
             current_gnss.is_valid ? "是" : "否",
             current_gnss.latitude, current_gnss.longitude);

    return current_gnss.is_valid ? ESP_OK : ESP_FAIL;
}

// 获取当前时间
esp_err_t eg800k_get_current_time(void)
{
    if (!mqtt_connected)
    {
        ESP_LOGE(TAG, "EG800K未连接，无法获取时间");
        return ESP_FAIL;
    }

    const char *at_cmd = "AT+CCLK?\r\n";
    ESP_LOGI(TAG, "发送时间查询: %s", at_cmd);

    uart_write_bytes(EG800K_UART_NUM, at_cmd, strlen(at_cmd));
    return ESP_OK;
}