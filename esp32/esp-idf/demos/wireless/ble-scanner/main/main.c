// // #include <stdio.h>
// // #include <string.h>
// // #include "freertos/FreeRTOS.h"
// // #include "freertos/task.h"
// // #include "esp_log.h"
// // #include "nvs_flash.h"
// // #include "esp_bt.h"
// // #include "esp_gap_ble_api.h"
// // #include "esp_bt_main.h"

// // #define TAG "BLE_SCAN"

// // // 扫描参数
// // static esp_ble_scan_params_t ble_scan_params = {
// //     .scan_type              = BLE_SCAN_TYPE_ACTIVE,    // 主动扫描
// //     .own_addr_type          = BLE_ADDR_TYPE_PUBLIC,
// //     .scan_filter_policy     = BLE_SCAN_FILTER_ALLOW_ALL,
// //     .scan_interval          = 0x50,   // 50ms (0x50 * 0.625ms)
// //     .scan_window            = 0x30,   // 30ms (0x30 * 0.625ms)
// //     .scan_duplicate         = BLE_SCAN_DUPLICATE_DISABLE
// // };

// // // GAP事件回调
// // static void esp_gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
// // {
// //     switch (event) {
// //     case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT: {
// //         ESP_LOGI(TAG, "扫描参数设置完成，开始扫描...");
// //         // 扫描持续时间：0表示持续扫描
// //         esp_ble_gap_start_scanning(0);
// //         break;
// //     }
// //     case ESP_GAP_BLE_SCAN_START_COMPLETE_EVT: {
// //         if (param->scan_start_cmpl.status != ESP_BT_STATUS_SUCCESS) {
// //             ESP_LOGE(TAG, "扫描启动失败，状态：%d", param->scan_start_cmpl.status);
// //         } else {
// //             ESP_LOGI(TAG, "扫描启动成功");
// //         }
// //         break;
// //     }
// //     case ESP_GAP_BLE_SCAN_RESULT_EVT: {
// //         esp_ble_gap_cb_param_t *scan_result = (esp_ble_gap_cb_param_t *)param;
// //         switch (scan_result->scan_rst.search_evt) {
// //         case ESP_GAP_SEARCH_INQ_RES_EVT: {
// //             // 打印设备MAC地址
// //             ESP_LOGI(TAG, "发现设备: %02x:%02x:%02x:%02x:%02x:%02x",
// //                      scan_result->scan_rst.bda[0],
// //                      scan_result->scan_rst.bda[1],
// //                      scan_result->scan_rst.bda[2],
// //                      scan_result->scan_rst.bda[3],
// //                      scan_result->scan_rst.bda[4],
// //                      scan_result->scan_rst.bda[5]);
            
// //             // 打印RSSI信号强度
// //             ESP_LOGI(TAG, "  RSSI: %d dBm", scan_result->scan_rst.rssi);
            
// //             // 如果有设备名称，打印出来
// //             uint8_t *adv_name = NULL;
// //             uint8_t adv_name_len = 0;
// //             adv_name = esp_ble_resolve_adv_data(scan_result->scan_rst.ble_adv,
// //                                                ESP_BLE_AD_TYPE_NAME_CMPL,
// //                                                &adv_name_len);
// //             if (adv_name != NULL) {
// //                 ESP_LOGI(TAG, "  名称: %.*s", adv_name_len, adv_name);
// //             }
// //             ESP_LOGI(TAG, "-----------------------------------");
// //             break;
// //         }
// //         case ESP_GAP_SEARCH_INQ_CMPL_EVT:
// //             ESP_LOGI(TAG, "扫描完成");
// //             break;
// //         default:
// //             break;
// //         }
// //         break;
// //     }
// //     case ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT: {
// //         if (param->scan_stop_cmpl.status != ESP_BT_STATUS_SUCCESS){
// //             ESP_LOGE(TAG, "扫描停止失败");
// //         } else {
// //             ESP_LOGI(TAG, "扫描已停止");
// //         }
// //         break;
// //     }
// //     default:
// //         break;
// //     }
// // }

// // void app_main(void)
// // {
// //     esp_err_t ret;
    
// //     ESP_LOGI(TAG, "========== BLE 扫描器启动 ==========");

// //     // 1. 初始化NVS
// //     ret = nvs_flash_init();
// //     if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
// //         ESP_ERROR_CHECK(nvs_flash_erase());
// //         ret = nvs_flash_init();
// //     }
// //     ESP_ERROR_CHECK(ret);

// //     // 2. 释放经典蓝牙内存（只用BLE）
// //     ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

// //     // 3. 初始化蓝牙控制器
// //     esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
// //     ret = esp_bt_controller_init(&bt_cfg);
// //     if (ret) {
// //         ESP_LOGE(TAG, "蓝牙控制器初始化失败: %s", esp_err_to_name(ret));
// //         return;
// //     }

// //     ret = esp_bt_controller_enable(ESP_BT_MODE_BLE);
// //     if (ret) {
// //         ESP_LOGE(TAG, "蓝牙控制器启用失败: %s", esp_err_to_name(ret));
// //         return;
// //     }

// //     // 4. 初始化Bluedroid协议栈
// //     ret = esp_bluedroid_init();
// //     if (ret) {
// //         ESP_LOGE(TAG, "Bluedroid初始化失败: %s", esp_err_to_name(ret));
// //         return;
// //     }

// //     ret = esp_bluedroid_enable();
// //     if (ret) {
// //         ESP_LOGE(TAG, "Bluedroid启用失败: %s", esp_err_to_name(ret));
// //         return;
// //     }

// //     // 5. 注册GAP回调
// //     ret = esp_ble_gap_register_callback(esp_gap_cb);
// //     if (ret){
// //         ESP_LOGE(TAG, "GAP回调注册失败: %x", ret);
// //         return;
// //     }

// //     // 6. 设置扫描参数
// //     ret = esp_ble_gap_set_scan_params(&ble_scan_params);
// //     if (ret){
// //         ESP_LOGE(TAG, "扫描参数设置失败: %x", ret);
// //         return;
// //     }

// //     ESP_LOGI(TAG, "初始化完成，等待扫描结果...");
// // }

// #include <stdio.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_log.h"
// #include "nvs_flash.h"
// #include "esp_bt.h"
// #include "esp_gap_ble_api.h"
// #include "esp_gatts_api.h"
// #include "esp_bt_main.h"
// #include "esp_gatt_common_api.h"
// #include "driver/gpio.h"

// #define TAG "BLE_ALERT"
// #define DEVICE_NAME "VB_Card"

// // 可选：使用GPIO进行断开提醒（如蜂鸣器、LED等）
// #define ALERT_GPIO GPIO_NUM_2  // 根据你的硬件修改
// #define ENABLE_ALERT_GPIO 1    // 1=启用GPIO提醒, 0=仅日志提醒

// // 简化的配置
// #define SERVICE_UUID   0x00FF
// #define PROFILE_ID     0

// typedef struct {
//     uint16_t gatts_if;
//     uint16_t conn_id;
//     esp_bd_addr_t mac;
//     bool is_connected;
// } ble_state_t;

// static ble_state_t ble_state = {
//     .gatts_if = ESP_GATT_IF_NONE,
//     .conn_id = 0xFFFF,
//     .is_connected = false,
// };

// // 广播数据
// static esp_ble_adv_data_t adv_data = {
//     .set_scan_rsp = false,
//     .include_name = true,
//     .include_txpower = false,
//     .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
// };

// static esp_ble_adv_params_t adv_params = {
//     .adv_int_min = 0x20,
//     .adv_int_max = 0x40,
//     .adv_type = ADV_TYPE_IND,
//     .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
//     .channel_map = ADV_CHNL_ALL,
//     .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
// };

// // 断开提醒函数
// void trigger_disconnect_alert(void)
// {
//     ESP_LOGW(TAG, "");
//     ESP_LOGW(TAG, "╔════════════════════════════════╗");
//     ESP_LOGW(TAG, "║    ⚠️  设备已断开连接！⚠️     ║");
//     ESP_LOGW(TAG, "║   MAC: %02X:%02X:%02X:%02X:%02X:%02X     ║",
//              ble_state.mac[0], ble_state.mac[1], ble_state.mac[2],
//              ble_state.mac[3], ble_state.mac[4], ble_state.mac[5]);
//     ESP_LOGW(TAG, "╚════════════════════════════════╝");
//     ESP_LOGW(TAG, "");

// #if ENABLE_ALERT_GPIO
//     // GPIO提醒：闪烁3次
//     for(int i = 0; i < 3; i++) {
//         gpio_set_level(ALERT_GPIO, 1);
//         vTaskDelay(pdMS_TO_TICKS(200));
//         gpio_set_level(ALERT_GPIO, 0);
//         vTaskDelay(pdMS_TO_TICKS(200));
//     }
// #endif
// }

// // GAP事件回调
// static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
// {
//     switch (event) {
//     case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
//         esp_ble_gap_start_advertising(&adv_params);
//         break;
        
//     case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
//         if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS) {
//             ESP_LOGI(TAG, "✓ 等待连接...");
//         }
//         break;

//     case ESP_GAP_BLE_SEC_REQ_EVT:
//         esp_ble_gap_security_rsp(param->ble_security.ble_req.bd_addr, true);
//         break;

//     case ESP_GAP_BLE_NC_REQ_EVT:
//         esp_ble_confirm_reply(param->ble_security.ble_req.bd_addr, true);
//         break;

//     case ESP_GAP_BLE_AUTH_CMPL_EVT:
//         if (param->ble_security.auth_cmpl.success) {
//             ESP_LOGI(TAG, "✓ 配对成功");
//         }
//         break;

//     default:
//         break;
//     }
// }

// // GATTS事件回调
// static void gatts_event_handler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if, esp_ble_gatts_cb_param_t *param)
// {
//     if (event == ESP_GATTS_REG_EVT) {
//         if (param->reg.status == ESP_GATT_OK) {
//             ble_state.gatts_if = gatts_if;
//             ESP_LOGI(TAG, "✓ GATT服务器已启动");
            
//             esp_ble_gap_set_device_name(DEVICE_NAME);
            
//             // 设置安全参数（无配对）
//             esp_ble_auth_req_t auth_req = ESP_LE_AUTH_NO_BOND;
//             esp_ble_io_cap_t iocap = ESP_IO_CAP_NONE;
//             uint8_t key_size = 16;
//             uint8_t init_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;
//             uint8_t rsp_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;
            
//             esp_ble_gap_set_security_param(ESP_BLE_SM_AUTHEN_REQ_MODE, &auth_req, sizeof(uint8_t));
//             esp_ble_gap_set_security_param(ESP_BLE_SM_IOCAP_MODE, &iocap, sizeof(uint8_t));
//             esp_ble_gap_set_security_param(ESP_BLE_SM_MAX_KEY_SIZE, &key_size, sizeof(uint8_t));
//             esp_ble_gap_set_security_param(ESP_BLE_SM_SET_INIT_KEY, &init_key, sizeof(uint8_t));
//             esp_ble_gap_set_security_param(ESP_BLE_SM_SET_RSP_KEY, &rsp_key, sizeof(uint8_t));
            
//             esp_ble_gap_config_adv_data(&adv_data);
            
//             // 创建简单服务
//             esp_ble_gatts_create_service(gatts_if,
//                 &(esp_gatt_srvc_id_t){
//                     .is_primary = true,
//                     .id.inst_id = 0,
//                     .id.uuid.len = ESP_UUID_LEN_16,
//                     .id.uuid.uuid.uuid16 = SERVICE_UUID,
//                 }, 4);
//         }
//         return;
//     }

//     if (gatts_if != ESP_GATT_IF_NONE && gatts_if != ble_state.gatts_if) {
//         return;
//     }

//     switch (event) {
//     case ESP_GATTS_CREATE_EVT:
//         esp_ble_gatts_start_service(param->create.service_handle);
//         break;

//     case ESP_GATTS_CONNECT_EVT:
//         // 记录MAC地址
//         memcpy(ble_state.mac, param->connect.remote_bda, 6);
//         ble_state.conn_id = param->connect.conn_id;
//         ble_state.is_connected = true;
        
//         ESP_LOGI(TAG, "");
//         ESP_LOGI(TAG, "╔════════════════════════════════╗");
//         ESP_LOGI(TAG, "║    ✓ 设备已连接               ║");
//         ESP_LOGI(TAG, "║   MAC: %02X:%02X:%02X:%02X:%02X:%02X     ║",
//                  ble_state.mac[0], ble_state.mac[1], ble_state.mac[2],
//                  ble_state.mac[3], ble_state.mac[4], ble_state.mac[5]);
//         ESP_LOGI(TAG, "╚════════════════════════════════╝");
//         ESP_LOGI(TAG, "");
        
//         esp_ble_gap_stop_advertising();
//         break;

//     case ESP_GATTS_DISCONNECT_EVT:
//         ble_state.is_connected = false;
//         ble_state.conn_id = 0xFFFF;
        
//         // 触发断开提醒
//         trigger_disconnect_alert();
        
//         // 重新开始广播
//         esp_ble_gap_start_advertising(&adv_params);
//         break;

//     default:
//         break;
//     }
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "========== BLE断开提醒系统 ==========");

//     // 初始化NVS
//     esp_err_t ret = nvs_flash_init();
//     if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
//         ESP_ERROR_CHECK(nvs_flash_erase());
//         ret = nvs_flash_init();
//     }
//     ESP_ERROR_CHECK(ret);

// #if ENABLE_ALERT_GPIO
//     // 配置GPIO用于提醒
//     gpio_config_t io_conf = {
//         .pin_bit_mask = (1ULL << ALERT_GPIO),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     gpio_config(&io_conf);
//     gpio_set_level(ALERT_GPIO, 0);
//     ESP_LOGI(TAG, "✓ GPIO%d 已配置为提醒输出", ALERT_GPIO);
// #endif

//     // 初始化蓝牙
//     ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));
    
//     esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
//     ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
//     ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));
//     ESP_ERROR_CHECK(esp_bluedroid_init());
//     ESP_ERROR_CHECK(esp_bluedroid_enable());

//     // 注册回调
//     ESP_ERROR_CHECK(esp_ble_gatts_register_callback(gatts_event_handler));
//     ESP_ERROR_CHECK(esp_ble_gap_register_callback(gap_event_handler));
//     ESP_ERROR_CHECK(esp_ble_gatts_app_register(PROFILE_ID));

//     ESP_LOGI(TAG, "✓ 系统已启动，设备名称: %s", DEVICE_NAME);
// }






#include <stdio.h>
#include <string.h>
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_gatt_common_api.h"
#include "esp_timer.h"

static const char *TAG = "BLE_DEMO";

#define DEVICE_NAME     "VB_Card"
#define SERVICE_UUID    0x180F  // 电池服务
#define CHAR_UUID       0x2A19  // 电量特征
#define PROFILE_ID      0

// 距离检测配置
#define RSSI_THRESHOLD      -70     // RSSI阈值（-70dBm约2-3米）
#define RSSI_CHECK_INTERVAL 5000    // 检测间隔（毫秒）
#define WEAK_SIGNAL_COUNT   3       // 连续弱信号次数后断开

static uint16_t service_handle = 0;
static uint16_t char_handle = 0;
static esp_gatt_if_t gl_profile_tab_gatts_if = ESP_GATT_IF_NONE;

// 距离监控相关变量
static bool is_connected = false;
static uint16_t current_conn_id = 0;
static esp_bd_addr_t connected_device_addr;
static int weak_signal_count = 0;
static esp_timer_handle_t rssi_timer = NULL;

// 修改为HID设备外观，让手机显示连接选项
static esp_ble_adv_data_t adv_data = {
    .set_scan_rsp = false,
    .include_name = true,
    .include_txpower = false,
    .appearance = 0x03C1,  // 0x03C1 = HID键盘外观，让手机显示连接选项
    .manufacturer_len = 0,
    .p_manufacturer_data = NULL,
    .service_data_len = 0,
    .p_service_data = NULL,
    .service_uuid_len = 0,
    .p_service_uuid = NULL,
    .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

// 扫描响应数据
static esp_ble_adv_data_t scan_rsp_data = {
    .set_scan_rsp = true,
    .include_name = true,
    .include_txpower = true,
    .appearance = 0x03C1,  // 保持与广播数据一致的HID键盘外观
    .manufacturer_len = 0,
    .p_manufacturer_data = NULL,
    .service_data_len = 0,
    .p_service_data = NULL,
    .service_uuid_len = 0,
    .p_service_uuid = NULL,
    .flag = 0,
};

static esp_ble_adv_params_t adv_params = {
    .adv_int_min = 0x20,        // 20ms
    .adv_int_max = 0x40,        // 40ms  
    .adv_type = ADV_TYPE_IND,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .channel_map = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

// 打印MAC地址的辅助函数
void print_mac_address() {
    const uint8_t* mac = esp_bt_dev_get_address();
    ESP_LOGI(TAG, "🔗 设备MAC地址: %02X:%02X:%02X:%02X:%02X:%02X", 
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

// RSSI检查定时器回调函数
static void rssi_timer_callback(void* arg) {
    if (is_connected && gl_profile_tab_gatts_if != ESP_GATT_IF_NONE) {
        ESP_LOGI(TAG, "检查信号强度中...");
        // 读取连接的RSSI值
        esp_err_t ret = esp_ble_gap_read_rssi(connected_device_addr);
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "读取RSSI失败: %s", esp_err_to_name(ret));
        }
    }
}

// 启动距离监控
static void start_distance_monitoring() {
    if (rssi_timer == NULL) {
        const esp_timer_create_args_t rssi_timer_args = {
            .callback = &rssi_timer_callback,
            .name = "rssi_check"
        };
        esp_err_t ret = esp_timer_create(&rssi_timer_args, &rssi_timer);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "创建RSSI定时器失败: %s", esp_err_to_name(ret));
            return;
        }
    }
    
    esp_err_t ret = esp_timer_start_periodic(rssi_timer, RSSI_CHECK_INTERVAL * 1000);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "距离监控已启动 (阈值: %d dBm, 间隔: %d ms)", RSSI_THRESHOLD, RSSI_CHECK_INTERVAL);
    } else {
        ESP_LOGE(TAG, "启动RSSI定时器失败: %s", esp_err_to_name(ret));
    }
}

// 停止距离监控
static void stop_distance_monitoring() {
    if (rssi_timer != NULL) {
        esp_timer_stop(rssi_timer);
        ESP_LOGI(TAG, "📶 停止距离监控");
    }
    weak_signal_count = 0;
}

// 配置安全参数 - 修改为绑定模式以支持配对管理
void configure_security_params() {
    ESP_LOGI(TAG, "⚙️ 配置安全参数...");
    
    // 使用绑定模式，支持配对管理
    esp_ble_auth_req_t auth_req = ESP_LE_AUTH_BOND;                 // 启用绑定
    esp_ble_io_cap_t iocap = ESP_IO_CAP_NONE;                       // 无IO能力
    uint8_t key_size = 16;                                          // 密钥长度
    uint8_t init_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;  // 初始密钥
    uint8_t rsp_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;   // 响应密钥
    uint32_t passkey = 0;                                           // 无密码
    uint8_t auth_option = ESP_BLE_ONLY_ACCEPT_SPECIFIED_AUTH_DISABLE; // 接受所有认证
    uint8_t oob_support = ESP_BLE_OOB_DISABLE;                      // 禁用OOB
    
    esp_ble_gap_set_security_param(ESP_BLE_SM_AUTHEN_REQ_MODE, &auth_req, sizeof(uint8_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_IOCAP_MODE, &iocap, sizeof(uint8_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_MAX_KEY_SIZE, &key_size, sizeof(uint8_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_INIT_KEY, &init_key, sizeof(uint8_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_RSP_KEY, &rsp_key, sizeof(uint8_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_STATIC_PASSKEY, &passkey, sizeof(uint32_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_ONLY_ACCEPT_SPECIFIED_SEC_AUTH, &auth_option, sizeof(uint8_t));
    esp_ble_gap_set_security_param(ESP_BLE_SM_OOB_SUPPORT, &oob_support, sizeof(uint8_t));
    
    ESP_LOGI(TAG, "✅ 安全参数配置完成（绑定模式 - 支持配对管理）");
}

// GAP 回调 - 增强配对处理
static void gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    ESP_LOGI(TAG, "GAP事件: %d", event);

    switch (event) {
    case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "广播数据设置完成，状态: %d", param->adv_data_cmpl.status);
        if (param->adv_data_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            esp_err_t ret = esp_ble_gap_config_adv_data(&scan_rsp_data);
            ESP_LOGI(TAG, "配置扫描响应数据: %s", esp_err_to_name(ret));
        }
        break;

    case ESP_GAP_BLE_SCAN_RSP_DATA_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "扫描响应数据设置完成，状态: %d", param->scan_rsp_data_cmpl.status);
        if (param->scan_rsp_data_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            esp_err_t ret = esp_ble_gap_start_advertising(&adv_params);
            ESP_LOGI(TAG, "启动广播: %s", esp_err_to_name(ret));
        }
        break;

    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
        if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "广播已启动成功！");
            ESP_LOGI(TAG, "设备名称: %s", DEVICE_NAME);
            ESP_LOGI(TAG, "设备类型: HID键盘 (让手机显示连接选项)");
            ESP_LOGI(TAG, "距离监控: 启用 (阈值: %d dBm)", RSSI_THRESHOLD);
            ESP_LOGI(TAG, "配对反馈: 断开时自动取消配对");
            print_mac_address();
            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "现在手机蓝牙设置应该显示连接按钮！");
            ESP_LOGI(TAG, "设备会根据距离自动断开连接");
            ESP_LOGI(TAG, "断开后会从手机配对列表中消失");
            ESP_LOGI(TAG, "=======================================");
        } else {
            ESP_LOGE(TAG, "广播启动失败，状态: %d", param->adv_start_cmpl.status);
        }
        break;

    case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
        ESP_LOGI(TAG, "📻 广播已停止");
        break;

    // 距离监控 - RSSI读取结果
    case ESP_GAP_BLE_READ_RSSI_COMPLETE_EVT:
        if (param->read_rssi_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            int8_t rssi = param->read_rssi_cmpl.rssi;
            ESP_LOGI(TAG, " 当前信号强度: %d dBm", rssi);
            
            if (rssi < RSSI_THRESHOLD) {
                weak_signal_count++;
                ESP_LOGW(TAG, " 信号弱 (%d/%d): %d dBm < %d dBm", 
                         weak_signal_count, WEAK_SIGNAL_COUNT, rssi, RSSI_THRESHOLD);
                
                if (weak_signal_count >= WEAK_SIGNAL_COUNT) {
                    ESP_LOGW(TAG, " 距离太远，主动断开连接");
                    esp_ble_gatts_close(gl_profile_tab_gatts_if, current_conn_id);
                    weak_signal_count = 0;
                }
            } else {
                if (weak_signal_count > 0) {
                    ESP_LOGI(TAG, " 信号恢复正常: %d dBm", rssi);
                }
                weak_signal_count = 0;  // 重置计数器
            }
        } else {
            ESP_LOGW(TAG, "📶 RSSI读取失败，状态: %d", param->read_rssi_cmpl.status);
        }
        break;

    // 配对相关事件处理
    case ESP_GAP_BLE_SEC_REQ_EVT:
        ESP_LOGI(TAG, " 收到安全请求，自动接受");
        esp_ble_gap_security_rsp(param->ble_security.ble_req.bd_addr, true);
        break;

    case ESP_GAP_BLE_NC_REQ_EVT:
        ESP_LOGI(TAG, " 数字比较请求，自动确认");
        esp_ble_confirm_reply(param->ble_security.ble_req.bd_addr, true);
        break;

    case ESP_GAP_BLE_KEY_EVT:
        ESP_LOGI(TAG, " 密钥事件 - 类型: %d", param->ble_security.ble_key.key_type);
        break;

    case ESP_GAP_BLE_AUTH_CMPL_EVT:
        if (param->ble_security.auth_cmpl.success) {
            ESP_LOGI(TAG, " 认证成功！");
            ESP_LOGI(TAG, " 配对完成，设备: " ESP_BD_ADDR_STR, 
                     ESP_BD_ADDR_HEX(param->ble_security.auth_cmpl.bd_addr));
            ESP_LOGI(TAG, " 设备已添加到手机配对列表");
        } else {
            ESP_LOGW(TAG, " 认证失败，原因: %d", param->ble_security.auth_cmpl.fail_reason);
            ESP_LOGI(TAG, " 但连接仍然可用");
        }
        break;

    case ESP_GAP_BLE_PASSKEY_REQ_EVT:
        ESP_LOGI(TAG, " 密码请求事件，自动响应");
        esp_ble_passkey_reply(param->ble_security.ble_req.bd_addr, true, 0);
        break;

    case ESP_GAP_BLE_OOB_REQ_EVT:
        ESP_LOGI(TAG, " OOB请求事件");
        uint8_t tk[16] = {1}; // 简单的TK
        esp_ble_oob_req_reply(param->ble_security.ble_req.bd_addr, tk, sizeof(tk));
        break;

    case ESP_GAP_BLE_LOCAL_IR_EVT:
        ESP_LOGI(TAG, " 本地身份解析密钥事件");
        break;

    case ESP_GAP_BLE_LOCAL_ER_EVT:
        ESP_LOGI(TAG, " 本地加密根密钥事件");
        break;

    default:
        ESP_LOGD(TAG, " 其他GAP事件: %d", event);
        break;
    }
}

// GATTS 回调
static void gatts_cb(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                     esp_ble_gatts_cb_param_t *param)
{
    ESP_LOGI(TAG, "GATTS事件: %d", event);

    switch (event) {
    case ESP_GATTS_REG_EVT:
        if (param->reg.status == ESP_GATT_OK) {
            gl_profile_tab_gatts_if = gatts_if;
            ESP_LOGI(TAG, "GATTS注册成功");
            
            // 设置设备名
            esp_err_t set_dev_name_ret = esp_ble_gap_set_device_name(DEVICE_NAME);
            ESP_LOGI(TAG, "设置设备名: %s", esp_err_to_name(set_dev_name_ret));
            
            // 配置安全参数
            configure_security_params();
            
            // 配置广播数据
            esp_err_t config_adv_ret = esp_ble_gap_config_adv_data(&adv_data);
            ESP_LOGI(TAG, "配置广播数据: %s", esp_err_to_name(config_adv_ret));

            // 创建服务
            esp_gatt_srvc_id_t service_id = {
                .is_primary = true,
                .id = {
                    .inst_id = 0,
                    .uuid = { .len = ESP_UUID_LEN_16, .uuid = {.uuid16 = SERVICE_UUID}}
                }
            };
            esp_err_t create_service_ret = esp_ble_gatts_create_service(gatts_if, &service_id, 4);
            ESP_LOGI(TAG, "创建服务: %s", esp_err_to_name(create_service_ret));
        } else {
            ESP_LOGE(TAG, "GATTS注册失败，状态: %d", param->reg.status);
        }
        break;

    case ESP_GATTS_CREATE_EVT:
        ESP_LOGI(TAG, "服务创建完成，句柄: %d", param->create.service_handle);
        service_handle = param->create.service_handle;
        
        esp_err_t start_service_ret = esp_ble_gatts_start_service(service_handle);
        ESP_LOGI(TAG, "启动服务: %s", esp_err_to_name(start_service_ret));

        // 添加特征
        esp_bt_uuid_t char_uuid = {.len = ESP_UUID_LEN_16, .uuid = {.uuid16 = CHAR_UUID}};
        esp_attr_value_t char_val = {
            .attr_max_len = 1,
            .attr_len = 1,
            .attr_value = (uint8_t[]){85},  // 85% 电量
        };
        esp_err_t add_char_ret = esp_ble_gatts_add_char(service_handle, &char_uuid,
                               ESP_GATT_PERM_READ,
                               ESP_GATT_CHAR_PROP_BIT_READ | ESP_GATT_CHAR_PROP_BIT_NOTIFY,
                               &char_val, NULL);
        ESP_LOGI(TAG, "添加特征: %s", esp_err_to_name(add_char_ret));
        break;

    case ESP_GATTS_ADD_CHAR_EVT:
        char_handle = param->add_char.attr_handle;
        ESP_LOGI(TAG, "特征添加完成，句柄: %d", char_handle);
        break;

    case ESP_GATTS_CONNECT_EVT:
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "设备连接成功！");
        ESP_LOGI(TAG, "客户端MAC: " ESP_BD_ADDR_STR, ESP_BD_ADDR_HEX(param->connect.remote_bda));
        ESP_LOGI(TAG, "连接ID: %d", param->connect.conn_id);
        ESP_LOGI(TAG, "设备类型: 模拟HID键盘");
        ESP_LOGI(TAG, "连接模式: 绑定模式");
        ESP_LOGI(TAG, "");
        
        // 保存连接信息
        is_connected = true;
        current_conn_id = param->connect.conn_id;
        memcpy(connected_device_addr, param->connect.remote_bda, sizeof(esp_bd_addr_t));
        
        // 启动距离监控
        start_distance_monitoring();
        
        esp_ble_gap_stop_advertising();
        break;

    case ESP_GATTS_DISCONNECT_EVT:
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, " 设备已断开连接");
        ESP_LOGI(TAG, " 断开原因: %d", param->disconnect.reason);
        
        // 停止距离监控
        is_connected = false;
        current_conn_id = 0;
        stop_distance_monitoring();
        
        // 主动取消配对 - 提供视觉反馈
        ESP_LOGI(TAG, " 主动取消配对，从手机配对列表中移除设备");
        esp_err_t remove_ret = esp_ble_remove_bond_device(connected_device_addr);
        if (remove_ret == ESP_OK) {
            ESP_LOGI(TAG, " 配对已取消，设备从手机列表中消失");
            ESP_LOGI(TAG, " 手机用户可通过配对列表变化感知断开状态");
        } else {
            ESP_LOGW(TAG, " 取消配对失败: %s", esp_err_to_name(remove_ret));
        }
        
        ESP_LOGI(TAG, " 重新开始广播，等待重新配对...");
        print_mac_address();
        ESP_LOGI(TAG, "");
        esp_ble_gap_start_advertising(&adv_params);
        break;

    case ESP_GATTS_READ_EVT:
        ESP_LOGI(TAG, " 客户端读取数据请求");
        // 准备响应数据
        esp_gatt_rsp_t rsp;
        memset(&rsp, 0, sizeof(esp_gatt_rsp_t));
        rsp.attr_value.handle = param->read.handle;
        rsp.attr_value.len = 1;
        rsp.attr_value.value[0] = 85; // 85% 电量
        esp_ble_gatts_send_response(gatts_if, param->read.conn_id, param->read.trans_id,
                                    ESP_GATT_OK, &rsp);
        break;

    case ESP_GATTS_WRITE_EVT:
        ESP_LOGI(TAG, " 客户端写入数据: 长度 %d", param->write.len);
        if (param->write.need_rsp) {
            esp_ble_gatts_send_response(gatts_if, param->write.conn_id, param->write.trans_id,
                                        ESP_GATT_OK, NULL);
        }
        break;

    default:
        ESP_LOGD(TAG, " 其他GATTS事件: %d", event);
        break;
    }
}

void app_main(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "========== BLE 设备启动 ==========");

    // 1. 初始化NVS
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGI(TAG, "NVS需要擦除，正在重新初始化...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " NVS初始化完成");

    // 2. 释放传统蓝牙内存
    ret = esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " 释放传统蓝牙内存");

    // 3. 初始化蓝牙控制器
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ret = esp_bt_controller_init(&bt_cfg);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " 蓝牙控制器初始化完成");

    ret = esp_bt_controller_enable(ESP_BT_MODE_BLE);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " 蓝牙控制器已启用");

    // 4. 初始化Bluedroid
    ret = esp_bluedroid_init();
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " Bluedroid初始化完成");

    ret = esp_bluedroid_enable();
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " Bluedroid已启用");

    // 5. 注册回调函数
    ret = esp_ble_gatts_register_callback(gatts_cb);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " GATTS回调已注册");

    ret = esp_ble_gap_register_callback(gap_cb);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " GAP回调已注册");

    // 6. 注册应用
    ret = esp_ble_gatts_app_register(PROFILE_ID);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, " 应用已注册");

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, " BLE 初始化完成！");
    ESP_LOGI(TAG, "⌨ 设备配置为HID键盘，手机会显示连接选项");
    ESP_LOGI(TAG, " 配置为无配对模式，可直接连接");
    ESP_LOGI(TAG, " 距离监控已启用，会根据信号强度自动断开");
    ESP_LOGI(TAG, " 等待设备广播启动...");
    ESP_LOGI(TAG, "=======================================");
}