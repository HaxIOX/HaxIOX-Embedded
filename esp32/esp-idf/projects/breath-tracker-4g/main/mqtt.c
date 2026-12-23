#include "mqtt.h"
#include "spi_mas.h"
#include "gm_502b.h"
#include "imu.h"
#include "config_manager.h"  // 新增
#include "alert_manager.h"   // 新增

static const char *TAG = "mqtt";
#define MQTT_WIFI_URL "mqtt://192.168.71.251:1883"

// === 全局变量 ===
mqtt_transport_t current_mqtt_transport = MQTT_TRANSPORT_WIFI;
QueueHandle_t command_queue = NULL;
static esp_mqtt_client_handle_t client = NULL;
static void mqtt_event_handler_(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
// ========================================
// === 统一MQTT接口实现 ===
// ========================================

esp_err_t unified_mqtt_publish(const char *topic, const char *data)
{
    if (topic == NULL || data == NULL)
    {
        ESP_LOGE(TAG, "参数无效");
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "发布消息 [%s]: %s -> %s",
             current_mqtt_transport == MQTT_TRANSPORT_WIFI ? "WiFi" : "4G",
             topic, data);

    switch (current_mqtt_transport)
    {
    case MQTT_TRANSPORT_WIFI:
        if (client == NULL)
        {
            ESP_LOGE(TAG, "WiFi MQTT客户端未初始化");
            return ESP_FAIL;
        }
        return esp_mqtt_client_publish(client, topic, data, 0, 1, 0) != -1 ? ESP_OK : ESP_FAIL;

    case MQTT_TRANSPORT_4G:
        return eg800k_mqtt_publish(topic, data);

    default:
        ESP_LOGE(TAG, "未知传输方式");
        return ESP_FAIL;
    }
}

esp_err_t unified_mqtt_subscribe(const char *topic)
{
    if (topic == NULL)
    {
        ESP_LOGE(TAG, "主题无效");
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "订阅主题 [%s]: %s",
             current_mqtt_transport == MQTT_TRANSPORT_WIFI ? "WiFi" : "4G", topic);

    switch (current_mqtt_transport)
    {
    case MQTT_TRANSPORT_WIFI:
        if (client == NULL)
        {
            ESP_LOGE(TAG, "WiFi MQTT客户端未初始化");
            return ESP_FAIL;
        }
        return esp_mqtt_client_subscribe(client, topic, 0) != -1 ? ESP_OK : ESP_FAIL;

    case MQTT_TRANSPORT_4G:
        return eg800k_mqtt_subscribe(topic);

    default:
        ESP_LOGE(TAG, "未知传输方式");
        return ESP_FAIL;
    }
}

void mqtt_set_transport(mqtt_transport_t transport)
{
    current_mqtt_transport = transport;
    ESP_LOGI(TAG, "传输方式设置为: %s",
             transport == MQTT_TRANSPORT_WIFI ? "WiFi" : "4G");
}

// ========================================
// === 初始化函数 ===
// ========================================

void mqtt_init_wifi(void)
{
    ESP_LOGI(TAG, "初始化WiFi MQTT");

    // 设置传输方式
    mqtt_set_transport(MQTT_TRANSPORT_WIFI);

    // 创建队列
    if (command_queue == NULL)
    {
        command_queue = xQueueCreate(10, sizeof(app_event_t));
        ESP_LOGI(TAG, "队列创建成功");
    }

    // 新增：初始化配置管理器和警报管理

    // 初始化网络
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(example_connect());

    // 启动MQTT客户端
    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_WIFI_URL,
    };

    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler_, NULL);
    esp_mqtt_client_start(client);

    // 启动控制任务
    xTaskCreate(central_control_task, "central_ctrl", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "WiFi MQTT初始化完成");
}

void mqtt_init_4g(void)
{
    ESP_LOGI(TAG, "初始化4G MQTT");

    // 设置传输方式
    mqtt_set_transport(MQTT_TRANSPORT_4G);

    // 创建队列
    if (command_queue == NULL)
    {
        command_queue = xQueueCreate(10, sizeof(app_event_t));
        ESP_LOGI(TAG, "队列创建成功");
    }

    eg800k_init();

    xTaskCreate(central_control_task, "central_ctrl", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "4G MQTT初始化完成");
}

// ========================================
// === 原有函数实现 ===
// ========================================

command_message_t parse_json_command(const char *data, int data_len)
{
    command_message_t cmd = {.id = CMD_ID_UNKNOWN, .param = 0};

    cJSON *root = cJSON_ParseWithLength(data, data_len);
    if (root == NULL)
        return cmd;

    cJSON *device = cJSON_GetObjectItemCaseSensitive(root, "device");
    cJSON *command = cJSON_GetObjectItemCaseSensitive(root, "cmd");

    if (!cJSON_IsString(device) || !cJSON_IsString(command))
    {
        cJSON_Delete(root);
        return cmd;
    }

    const char *device_str = device->valuestring;
    const char *cmd_str = command->valuestring;

    // 命令映射
    if (strcmp(device_str, "cam") == 0)
    {
        cmd.id = strcmp(cmd_str, "on") == 0 ? CMD_ID_CAM_ON : strcmp(cmd_str, "off") == 0 ? CMD_ID_CAM_OFF
                                                                                          : CMD_ID_UNKNOWN;
    }
    else if (strcmp(device_str, "502b") == 0)
    {
        cmd.id = strcmp(cmd_str, "on") == 0 ? CMD_ID_502B_ON : strcmp(cmd_str, "off") == 0 ? CMD_ID_502B_OFF
                                                                                           : CMD_ID_UNKNOWN;
    }
    else if (strcmp(device_str, "imu") == 0)
    {
        cmd.id = strcmp(cmd_str, "sta") == 0 ? CMD_ID_IMU_START_UPLOAD : strcmp(cmd_str, "sto") == 0 ? CMD_ID_IMU_STOP_UPLOAD
                                                                                                     : CMD_ID_UNKNOWN;
    }

    // 解析参数
    cJSON *param = cJSON_GetObjectItemCaseSensitive(root, "param");
    if (cJSON_IsNumber(param))
    {
        cmd.param = param->valueint;
    }

    cJSON_Delete(root);
    return cmd;
}

static void mqtt_event_handler_(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch ((esp_mqtt_event_id_t)event_id)
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "WiFi MQTT连接成功");
        esp_mqtt_client_subscribe(client, "/topic/qos0", 0);
        // 新增：订阅配置主题
        esp_mqtt_client_subscribe(client, "/terminals/T001/config/set", 0);
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "收到消息: %.*s", event->data_len, event->data);

        // 新增：检查是否为配置消息
        if (strncmp(event->topic, "/terminals/T001/config/set", event->topic_len) == 0) {
            ESP_LOGI(TAG, "收到配置更新消息");
            
            // 创建一个以null结尾的字符串
            char *config_data = malloc(event->data_len + 1);
            if (config_data) {
                memcpy(config_data, event->data, event->data_len);
                config_data[event->data_len] = '\0';
                
                if (config_manager_parse_json(config_data) == ESP_OK) {
                    config_manager_print_config();
                    // 启动警报管理器
                    alert_manager_start();
                }
                
                free(config_data);
            }
            break;
        }

        // 原有的命令解析逻辑
        command_message_t cmd = parse_json_command(event->data, event->data_len);
        if (cmd.id != CMD_ID_UNKNOWN)
        {
            app_event_t event_msg = {
                .type = EVENT_TYPE_MQTT_COMMAND,
                .payload.mqtt_cmd = cmd};
            xQueueSend(command_queue, &event_msg, pdMS_TO_TICKS(100));
        }
        break;

    default:
        break;
    }
}

void central_control_task(void *pvParameters)
{
    app_event_t received_event;
    const char *cmd_str = NULL;

    ESP_LOGI(TAG, "控制任务启动");

    while (1)
    {
        if (xQueueReceive(command_queue, &received_event, portMAX_DELAY) == pdTRUE)
        {

            if (received_event.type == EVENT_TYPE_MQTT_COMMAND)
            {
                command_message_t mqtt_cmd = received_event.payload.mqtt_cmd;
                ESP_LOGI(TAG, "处理命令: ID=%d", mqtt_cmd.id);

                switch (mqtt_cmd.id)
                {
                case CMD_ID_502B_ON:
                    send_gm502b_command(SENSOR_CMD_POWER_ON, 0);
                    break;
                case CMD_ID_502B_OFF:
                    send_gm502b_command(SENSOR_CMD_POWER_OFF, 0);
                    break;
                case CMD_ID_CAM_ON:
                    cmd_str = "cam_on";
                    break;
                case CMD_ID_CAM_OFF:
                    cmd_str = "cam_off";
                    break;
                case CMD_ID_IMU_START_UPLOAD:
                    if (imu_ctrl_queue != NULL)
                    {
                        xQueueSend(imu_ctrl_queue, &mqtt_cmd, pdMS_TO_TICKS(100));
                    }
                    break;
                case CMD_ID_IMU_STOP_UPLOAD:
                    if (imu_ctrl_queue != NULL)
                    {
                        xQueueSend(imu_ctrl_queue, &mqtt_cmd, pdMS_TO_TICKS(100));
                    }
                    break;

                default:
                    ESP_LOGW(TAG, "未知命令: %d", mqtt_cmd.id);
                    break;
                }
            }
            else if (received_event.type == EVENT_TYPE_BUTTON)
            {
                button_event_t btn_event = received_event.payload.button_event;
                ESP_LOGI(TAG, "处理按键事件: %d", btn_event);

                switch (btn_event)
                {
                case EVENT_PWR_SHORT_PRESS:
                    cmd_str = "take_photo";
                    break;
                default:
                    break;
                }
            }
            // SPI发送
            if (cmd_str)
            {
                cJSON *root = cJSON_CreateObject();
                cJSON_AddStringToObject(root, "cmd", cmd_str);
                char *json_string = cJSON_PrintUnformatted(root);
                if (json_string)
                {
                    spi_master_send_data((uint8_t *)json_string, strlen(json_string));
                    ESP_LOGI(TAG, "SPI发送: %s", json_string);
                    free(json_string);
                }
                cJSON_Delete(root);
                cmd_str = NULL;
            }
        }
    }
}

void data_publish_task(void *pvParameters)
{
    int counter = 0;

    // 等待MQTT初始化完成
    vTaskDelay(5000 / portTICK_PERIOD_MS);

    // 订阅控制主题
    unified_mqtt_subscribe("/topic/qos0");

    ESP_LOGI(TAG, "开始发布数据");

    while (1)
    {
        // 构建状态数据
        cJSON *json = cJSON_CreateObject();
        cJSON_AddStringToObject(json, "device", "esp32");
        cJSON_AddStringToObject(json, "transport",
                                current_mqtt_transport == MQTT_TRANSPORT_WIFI ? "wifi" : "4g");
        cJSON_AddNumberToObject(json, "counter", counter);
        cJSON_AddNumberToObject(json, "free_heap", esp_get_free_heap_size());

        // 新增：如果配置已加载，添加用户信息
        if (g_config_loaded) {
            cJSON_AddStringToObject(json, "terminalId", g_app_config.terminal_id);
            cJSON_AddStringToObject(json, "userName", g_app_config.user_name);
            cJSON_AddStringToObject(json, "configLoaded", "true");
        } else {
            cJSON_AddStringToObject(json, "configLoaded", "false");
        }

        char *json_string = cJSON_PrintUnformatted(json);
        if (json_string)
        {
            // 使用统一接口发布（自动选择WiFi或4G）
            unified_mqtt_publish("/status", json_string);
            ESP_LOGI(TAG, "数据发布: %s", json_string);
            free(json_string);
        }

        cJSON_Delete(json);
        counter++;

        // 每10秒发布一次
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}