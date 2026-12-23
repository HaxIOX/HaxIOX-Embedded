#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "protocol_examples_common.h" // For common Wi-Fi configuration

// MQTT includes
#include "mqtt_client.h"
#include "esp_tls.h"
#include "esp_ota_ops.h" // For getting app description, useful for client_id

// 定义日志标签
static const char *TAG = "RADAR_UART";

// --- Wi-Fi 配置 ---
#define WIFI_SSID      "YOUR_WIFI_SSID"      // <-- 请修改为你的 Wi-Fi 名称
#define WIFI_PASSWORD  "YOUR_WIFI_PASSWORD"  // <-- 请修改为你的 Wi-Fi 密码

// --- MQTT 配置 ---
#define MQTT_BROKER_URI  "mqtt://broker.emqx.io:1883" // <-- 请修改为你的 MQTT Broker URI
#define MQTT_TOPIC_RADAR "radar/people_count"        // <-- MQTT 发布主题

// --- UART1 配置 (连接雷达模组) ---
#define UART1_NUM               UART_NUM_1
#define UART1_TX_PIN            GPIO_NUM_17
#define UART1_RX_PIN            GPIO_NUM_18
#define UART1_BUF_SIZE          (1024)
#define UART1_BAUD_RATE         921600          // **重要：已更正为 921600bps，根据手册 **

// --- UART0 配置（用于日志打印和转发输出） ---
#define UART0_NUM               UART_NUM_0
#define UART0_BAUD_RATE         115200
#define UART0_BUF_SIZE          (1024)

// 雷达模组数据包结构体 (根据手册协议部分定义) [cite: 147]
typedef struct {
    uint8_t header[2];      // 帧头: 55 AA [cite: 149]
    uint8_t byte_count;     // 字节数 (从 type 开始到异或校验结束的字节数) [cite: 150]
    uint8_t type;           // 数据包类型，0x03 为人流统计数据包 [cite: 152]
    uint16_t device_id;     // 设备ID
    uint16_t enter_count;   // 进门次数
    uint16_t exit_count;    // 出门次数
    uint8_t checksum;       // 异或校验 (从 type 开始到出门次数结束的异或值)
} radar_data_packet_t;

// MQTT 客户端句柄
esp_mqtt_client_handle_t mqtt_client;

/**
 * @brief 初始化 UART1
 */
void uart1_init(void) {
    uart_config_t uart_config = {
        .baud_rate = UART1_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };

    ESP_ERROR_CHECK(uart_driver_install(UART1_NUM, UART1_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART1_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART1_NUM, UART1_TX_PIN, UART1_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    ESP_LOGI(TAG, "UART1 初始化完成，TX:%d, RX:%d, 波特率:%d", UART1_TX_PIN, UART1_RX_PIN, UART1_BAUD_RATE);
}

/**
 * @brief 初始化 UART0
 */
void uart0_init(void) {
    uart_config_t uart_config = {
        .baud_rate = UART0_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };

    ESP_ERROR_CHECK(uart_driver_install(UART0_NUM, UART0_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART0_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART0_NUM, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    ESP_LOGI(TAG, "UART0 初始化完成，波特率:%d", UART0_BAUD_RATE);
}

/**
 * @brief 计算异或校验和
 */
uint8_t calculate_checksum(const uint8_t *data, size_t len) {
    uint8_t checksum = 0;
    for (size_t i = 0; i < len; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

/**
 * @brief 解析雷达数据包并打印详细信息，同时发布到 MQTT
 * @param packet_data 指向数据包完整内容的指针（从55 AA开始）
 * @param packet_len 数据包完整长度
 */
void parse_and_print_radar_data(const uint8_t *packet_data, int packet_len) {
    // 检查帧头和最小长度
    if (packet_len < 9 || packet_data[0] != 0x55 || packet_data[1] != 0xAA) {
        ESP_LOGW(TAG, "非有效雷达数据包: 帧头或长度不符。");
        return;
    }

    uint8_t byte_count_from_packet = packet_data[2];
    int expected_total_len = 2 + 1 + byte_count_from_packet;

    if (packet_len != expected_total_len) {
        ESP_LOGW(TAG, "数据包长度不匹配！实际接收长度: %d, 协议预期长度: %d (根据字节数字段)", packet_len, expected_total_len);
        return;
    }

    radar_data_packet_t packet;
    memcpy(packet.header, packet_data, 2);
    packet.byte_count = packet_data[2];
    packet.type = packet_data[3];
    packet.device_id = (packet_data[5] << 8) | packet_data[4];
    packet.enter_count = (packet_data[7] << 8) | packet_data[6];
    packet.exit_count = (packet_data[9] << 8) | packet_data[8];
    packet.checksum = packet_data[10];

    // 校验和计算：根据手册示例，校验内容为 type 到出门次数的最后一个字节，不包含校验位自身
    // 示例：55 AA 09 03 00 00 03 00 09
    // 校验范围：03 00 00 03 00 00 (type, device_id, enter_count, exit_count)
    uint8_t calculated_checksum = calculate_checksum(&packet_data[3], packet.byte_count - 1);

    ESP_LOGI(TAG, "--- 雷达数据包解析 ---");
    ESP_LOGI(TAG, "进门人数: %d, 出门人数: %d", packet.enter_count, packet.exit_count); // 按照要求打印
    ESP_LOGI(TAG, "原始数据 (HEX):");
    ESP_LOG_BUFFER_HEXDUMP(TAG, packet_data, packet_len, ESP_LOG_INFO);
    ESP_LOGI(TAG, "帧头: 0x%02X 0x%02X", packet.header[0], packet.header[1]);
    ESP_LOGI(TAG, "字节数 (从Type到校验): %d (0x%02X)", packet.byte_count, packet.byte_count);
    ESP_LOGI(TAG, "数据类型: 0x%02X (%s)", packet.type, (packet.type == 0x03 ? "人流统计数据" : "未知"));
    ESP_LOGI(TAG, "设备ID: 0x%04X", packet.device_id);
    ESP_LOGI(TAG, "接收校验和: 0x%02X", packet.checksum);
    ESP_LOGI(TAG, "计算校验和: 0x%02X", calculated_checksum);

    if (packet.checksum == calculated_checksum) {
        ESP_LOGI(TAG, "校验和匹配: OK");

        // 如果校验和匹配，准备并发布 MQTT 消息
        if (esp_mqtt_client_is_connected(mqtt_client)) {
            char mqtt_payload[128];
            // 按照需求，将进门人数和出门人数格式化为字符串
            snprintf(mqtt_payload, sizeof(mqtt_payload), "{\"enter_count\":%d, \"exit_count\":%d}", packet.enter_count, packet.exit_count);
            
            int msg_id = esp_mqtt_client_publish(mqtt_client, MQTT_TOPIC_RADAR, mqtt_payload, 0, 1, 0);
            if (msg_id != -1) {
                ESP_LOGI(TAG, "成功发布 MQTT 消息，msg_id=%d", msg_id);
            } else {
                ESP_LOGE(TAG, "发布 MQTT 消息失败");
            }
        } else {
            ESP_LOGW(TAG, "MQTT 客户端未连接，无法发布数据");
        }
    } else {
        ESP_LOGW(TAG, "校验和不匹配: ERROR！");
    }
    ESP_LOGI(TAG, "----------------------");
}

/**
 * @brief UART 数据转发和解析任务
 */
void uart_forward_task(void *pvParameters) {
    static uint8_t rx_buffer[UART1_BUF_SIZE * 2];
    int rx_buffer_idx = 0;

    ESP_LOGI(TAG, "UART 数据接收与解析任务启动...");

    while (1) {
        int len = uart_read_bytes(UART1_NUM, &rx_buffer[rx_buffer_idx], UART1_BUF_SIZE * 2 - rx_buffer_idx, 20 / portTICK_PERIOD_MS);
        if (len > 0) {
            rx_buffer_idx += len;
            ESP_LOGD(TAG, "UART1 接收到 %d 字节，当前缓冲区总长度: %d", len, rx_buffer_idx);
            ESP_LOG_BUFFER_HEXDUMP(TAG, rx_buffer, rx_buffer_idx, ESP_LOG_DEBUG);

            int bytes_processed = 0;
            while (rx_buffer_idx - bytes_processed >= 2) {
                // 查找帧头 55 AA
                if (rx_buffer[bytes_processed] == 0x55 && rx_buffer[bytes_processed + 1] == 0xAA) {
                    if (rx_buffer_idx - bytes_processed >= 3) {
                        uint8_t byte_count = rx_buffer[bytes_processed + 2];
                        int expected_packet_len = 2 + 1 + byte_count;

                        if (expected_packet_len < 9 || expected_packet_len > UART1_BUF_SIZE * 2) { // 检查包长度合理性
                            ESP_LOGW(TAG, "检测到异常包长度: %d。跳过此帧同步点。", expected_packet_len);
                            bytes_processed++; // 跳过当前字节，尝试下一个作为帧头
                            continue;
                        }

                        if (rx_buffer_idx - bytes_processed >= expected_packet_len) {
                            parse_and_print_radar_data(&rx_buffer[bytes_processed], expected_packet_len);
                            bytes_processed += expected_packet_len;
                        } else {
                            // 帧头已找到，但包不完整，等待更多数据
                            break;
                        }
                    } else {
                        // 找到帧头，但还不足以读取byte_count，等待更多数据
                        break;
                    }
                } else {
                    // 未找到帧头，移动一个字节继续查找
                    bytes_processed++;
                }
                
                if (bytes_processed >= rx_buffer_idx) {
                    break;
                }
            }
            
            if (bytes_processed > 0 && bytes_processed < rx_buffer_idx) {
                memmove(rx_buffer, &rx_buffer[bytes_processed], rx_buffer_idx - bytes_processed);
                rx_buffer_idx -= bytes_processed;
            } else if (bytes_processed == rx_buffer_idx) {
                rx_buffer_idx = 0;
            } else if (rx_buffer_idx >= (UART1_BUF_SIZE * 2 - 100)) {
                ESP_LOGW(TAG, "接收缓冲区接近满且未找到有效帧头，清空部分数据。");
                rx_buffer_idx = 0;
            }
        }
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}

/**
 * @brief 定时发送 AT+START 命令任务
 */
void send_at_start_task(void *pvParameters) {
    const char *start_command = "AT+START\n";
    ESP_LOGI(TAG, "AT+START 发送任务启动...");
    while (1) {
        ESP_LOG_BUFFER_HEXDUMP(TAG, start_command, strlen(start_command), ESP_LOG_INFO); // 打印实际发送的字节
        uart_write_bytes(UART1_NUM, start_command, strlen(start_command));
        ESP_LOGI(TAG, "周期性发送 AT+START 到雷达模组。");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

/**
 * @brief MQTT 事件处理函数
 */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32, base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;
    int msg_id;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        msg_id = esp_mqtt_client_subscribe(client, MQTT_TOPIC_RADAR, 0); // 可以选择订阅自己的主题
        ESP_LOGI(TAG, "成功订阅 MQTT 主题, msg_id=%d", msg_id);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
        printf("DATA=%.*s\r\n", event->data_len, event->data);
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            ESP_LOGI(TAG, "Last error code: 0x%x", event->error_handle->connect_return_code);
        }
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event_id);
        break;
    }
}

/**
 * @brief 初始化 MQTT 客户端
 */
static void mqtt_app_start(void) {
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}

/**
 * @brief Wi-Fi 事件处理函数
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "Wi-Fi disconnected. Retrying...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:%d.%d.%d.%d", IP2STR(&event->ip_info.ip));
        // Wi-Fi 连接成功后启动 MQTT
        mqtt_app_start();
    }
}

/**
 * @brief 初始化 Wi-Fi
 */
void wifi_init_sta(void) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH, // For WPA3 compatible
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi 初始化完成，连接 SSID:%s", WIFI_SSID);
}


/**
 * @brief 主函数
 */
void app_main(void) {
    ESP_LOGI(TAG, "--- ESP32-S3 雷达模组通信与 MQTT 上传示例 ---");

    // 初始化 NVS (非易失性存储，Wi-Fi 需要)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 初始化 UART1 (连接雷达模组)
    uart1_init();

    // 初始化 UART0 (连接电脑用于调试打印)
    uart0_init();

    // 初始化 Wi-Fi
    wifi_init_sta();

    // 创建数据转发和解析任务
    xTaskCreate(uart_forward_task, "uart_forward_task", 4096, NULL, 10, NULL);

    // 创建定时发送 AT+START 命令任务
    xTaskCreate(send_at_start_task, "send_at_start_task", 2048, NULL, 5, NULL);

    ESP_LOGI(TAG, "所有任务已启动。等待 Wi-Fi 连接和数据接收...");
}