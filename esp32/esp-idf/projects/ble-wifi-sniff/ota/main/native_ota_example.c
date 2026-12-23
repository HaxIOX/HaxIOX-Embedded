// /* OTA example

//    This example code is in the Public Domain (or CC0 licensed, at your option.)

//    Unless required by applicable law or agreed to in writing, this
//    software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
//    CONDITIONS OF ANY KIND, either express or implied.
// */
// #include <string.h>
// #include <inttypes.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_system.h"
// #include "esp_event.h"
// #include "esp_log.h"
// #include "esp_ota_ops.h"
// #include "esp_app_format.h"
// #include "esp_http_client.h"
// #include "esp_flash_partitions.h"
// #include "esp_partition.h"
// #include "nvs.h"
// #include "nvs_flash.h"
// #include "driver/gpio.h"
// #include "protocol_examples_common.h"
// #include "errno.h"

// #if CONFIG_EXAMPLE_CONNECT_WIFI
// #include "esp_wifi.h"
// #endif

// #define BUFFSIZE 1024
// #define HASH_LEN 32 /* SHA-256 digest length */

// static const char *TAG = "native_ota_example";
// /*an ota data write buffer ready to write to the flash*/
// static char ota_write_data[BUFFSIZE + 1] = { 0 };
// extern const uint8_t server_cert_pem_start[] asm("_binary_ca_cert_pem_start");
// extern const uint8_t server_cert_pem_end[] asm("_binary_ca_cert_pem_end");

// #define OTA_URL_SIZE 256

// static void http_cleanup(esp_http_client_handle_t client)
// {
//     esp_http_client_close(client);
//     esp_http_client_cleanup(client);
// }

// static void __attribute__((noreturn)) task_fatal_error(void)
// {
//     ESP_LOGE(TAG, "Exiting task due to fatal error...");
//     (void)vTaskDelete(NULL);

//     while (1) {
//         ;
//     }
// }

// static void print_sha256 (const uint8_t *image_hash, const char *label)
// {
//     char hash_print[HASH_LEN * 2 + 1];
//     hash_print[HASH_LEN * 2] = 0;
//     for (int i = 0; i < HASH_LEN; ++i) {
//         sprintf(&hash_print[i * 2], "%02x", image_hash[i]);
//     }
//     ESP_LOGI(TAG, "%s: %s", label, hash_print);
// }

// static void infinite_loop(void)
// {
//     int i = 0;
//     ESP_LOGI(TAG, "When a new firmware is available on the server, press the reset button to download it");
//     while(1) {
//         ESP_LOGI(TAG, "Waiting for a new firmware ... %d", ++i);
//         vTaskDelay(2000 / portTICK_PERIOD_MS);
//     }
// }

// static void ota_example_task(void *pvParameter)
// {
//     esp_err_t err;
//     /* update handle : set by esp_ota_begin(), must be freed via esp_ota_end() */
//     esp_ota_handle_t update_handle = 0 ;
//     const esp_partition_t *update_partition = NULL;

//     ESP_LOGI(TAG, "Starting OTA example task");

//     const esp_partition_t *configured = esp_ota_get_boot_partition();
//     const esp_partition_t *running = esp_ota_get_running_partition();

//     if (configured != running) {
//         ESP_LOGW(TAG, "Configured OTA boot partition at offset 0x%08"PRIx32", but running from offset 0x%08"PRIx32,
//                  configured->address, running->address);
//         ESP_LOGW(TAG, "(This can happen if either the OTA boot data or preferred boot image become corrupted somehow.)");
//     }
//     ESP_LOGI(TAG, "Running partition type %d subtype %d (offset 0x%08"PRIx32")",
//              running->type, running->subtype, running->address);

//     esp_http_client_config_t config = {
//         .url = CONFIG_EXAMPLE_FIRMWARE_UPG_URL,
//         .cert_pem = (char *)server_cert_pem_start,
//         .timeout_ms = CONFIG_EXAMPLE_OTA_RECV_TIMEOUT,
//         .keep_alive_enable = true,
//     };

// #ifdef CONFIG_EXAMPLE_FIRMWARE_UPGRADE_URL_FROM_STDIN
//     char url_buf[OTA_URL_SIZE];
//     if (strcmp(config.url, "FROM_STDIN") == 0) {
//         example_configure_stdin_stdout();
//         fgets(url_buf, OTA_URL_SIZE, stdin);
//         int len = strlen(url_buf);
//         url_buf[len - 1] = '\0';
//         config.url = url_buf;
//     } else {
//         ESP_LOGE(TAG, "Configuration mismatch: wrong firmware upgrade image url");
//         abort();
//     }
// #endif

// #ifdef CONFIG_EXAMPLE_SKIP_COMMON_NAME_CHECK
//     config.skip_cert_common_name_check = true;
// #endif

//     esp_http_client_handle_t client = esp_http_client_init(&config);
//     if (client == NULL) {
//         ESP_LOGE(TAG, "Failed to initialise HTTP connection");
//         task_fatal_error();
//     }
//     err = esp_http_client_open(client, 0);
//     if (err != ESP_OK) {
//         ESP_LOGE(TAG, "Failed to open HTTP connection: %s", esp_err_to_name(err));
//         esp_http_client_cleanup(client);
//         task_fatal_error();
//     }
//     esp_http_client_fetch_headers(client);

//     update_partition = esp_ota_get_next_update_partition(NULL);
//     assert(update_partition != NULL);
//     ESP_LOGI(TAG, "Writing to partition subtype %d at offset 0x%"PRIx32,
//              update_partition->subtype, update_partition->address);

//     int binary_file_length = 0;
//     /*deal with all receive packet*/
//     bool image_header_was_checked = false;
//     while (1) {
//         int data_read = esp_http_client_read(client, ota_write_data, BUFFSIZE);
//         if (data_read < 0) {
//             ESP_LOGE(TAG, "Error: SSL data read error");
//             http_cleanup(client);
//             task_fatal_error();
//         } else if (data_read > 0) {
//             if (image_header_was_checked == false) {
//                 esp_app_desc_t new_app_info;
//                 if (data_read > sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t)) {
//                     // check current version with downloading
//                     memcpy(&new_app_info, &ota_write_data[sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t)], sizeof(esp_app_desc_t));
//                     ESP_LOGI(TAG, "New firmware version: %s", new_app_info.version);

//                     esp_app_desc_t running_app_info;
//                     if (esp_ota_get_partition_description(running, &running_app_info) == ESP_OK) {
//                         ESP_LOGI(TAG, "Running firmware version: %s", running_app_info.version);
//                     }

//                     const esp_partition_t* last_invalid_app = esp_ota_get_last_invalid_partition();
//                     esp_app_desc_t invalid_app_info;
//                     if (esp_ota_get_partition_description(last_invalid_app, &invalid_app_info) == ESP_OK) {
//                         ESP_LOGI(TAG, "Last invalid firmware version: %s", invalid_app_info.version);
//                     }

//                     // check current version with last invalid partition
//                     if (last_invalid_app != NULL) {
//                         if (memcmp(invalid_app_info.version, new_app_info.version, sizeof(new_app_info.version)) == 0) {
//                             ESP_LOGW(TAG, "New version is the same as invalid version.");
//                             ESP_LOGW(TAG, "Previously, there was an attempt to launch the firmware with %s version, but it failed.", invalid_app_info.version);
//                             ESP_LOGW(TAG, "The firmware has been rolled back to the previous version.");
//                             http_cleanup(client);
//                             infinite_loop();
//                         }
//                     }
// #ifndef CONFIG_EXAMPLE_SKIP_VERSION_CHECK
//                     if (memcmp(new_app_info.version, running_app_info.version, sizeof(new_app_info.version)) == 0) {
//                         ESP_LOGW(TAG, "Current running version is the same as a new. We will not continue the update.");
//                         http_cleanup(client);
//                         infinite_loop();
//                     }
// #endif

//                     image_header_was_checked = true;

//                     err = esp_ota_begin(update_partition, OTA_WITH_SEQUENTIAL_WRITES, &update_handle);
//                     if (err != ESP_OK) {
//                         ESP_LOGE(TAG, "esp_ota_begin failed (%s)", esp_err_to_name(err));
//                         http_cleanup(client);
//                         esp_ota_abort(update_handle);
//                         task_fatal_error();
//                     }
//                     ESP_LOGI(TAG, "esp_ota_begin succeeded");
//                 } else {
//                     ESP_LOGE(TAG, "received package is not fit len");
//                     http_cleanup(client);
//                     esp_ota_abort(update_handle);
//                     task_fatal_error();
//                 }
//             }
//             err = esp_ota_write( update_handle, (const void *)ota_write_data, data_read);
//             if (err != ESP_OK) {
//                 http_cleanup(client);
//                 esp_ota_abort(update_handle);
//                 task_fatal_error();
//             }
//             binary_file_length += data_read;
//             ESP_LOGD(TAG, "Written image length %d", binary_file_length);
//         } else if (data_read == 0) {
//            /*
//             * As esp_http_client_read never returns negative error code, we rely on
//             * `errno` to check for underlying transport connectivity closure if any
//             */
//             if (errno == ECONNRESET || errno == ENOTCONN) {
//                 ESP_LOGE(TAG, "Connection closed, errno = %d", errno);
//                 break;
//             }
//             if (esp_http_client_is_complete_data_received(client) == true) {
//                 ESP_LOGI(TAG, "Connection closed");
//                 break;
//             }
//         }
//     }
//     ESP_LOGI(TAG, "Total Write binary data length: %d", binary_file_length);
//     if (esp_http_client_is_complete_data_received(client) != true) {
//         ESP_LOGE(TAG, "Error in receiving complete file");
//         http_cleanup(client);
//         esp_ota_abort(update_handle);
//         task_fatal_error();
//     }

//     err = esp_ota_end(update_handle);
//     if (err != ESP_OK) {
//         if (err == ESP_ERR_OTA_VALIDATE_FAILED) {
//             ESP_LOGE(TAG, "Image validation failed, image is corrupted");
//         } else {
//             ESP_LOGE(TAG, "esp_ota_end failed (%s)!", esp_err_to_name(err));
//         }
//         http_cleanup(client);
//         task_fatal_error();
//     }

//     err = esp_ota_set_boot_partition(update_partition);
//     if (err != ESP_OK) {
//         ESP_LOGE(TAG, "esp_ota_set_boot_partition failed (%s)!", esp_err_to_name(err));
//         http_cleanup(client);
//         task_fatal_error();
//     }
//     ESP_LOGI(TAG, "Prepare to restart system!");
//     esp_restart();
//     return ;
// }

// static bool diagnostic(void)
// {
//     gpio_config_t io_conf;
//     io_conf.intr_type    = GPIO_INTR_DISABLE;
//     io_conf.mode         = GPIO_MODE_INPUT;
//     io_conf.pin_bit_mask = (1ULL << CONFIG_EXAMPLE_GPIO_DIAGNOSTIC);
//     io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
//     io_conf.pull_up_en   = GPIO_PULLUP_ENABLE;
//     gpio_config(&io_conf);

//     ESP_LOGI(TAG, "Diagnostics (5 sec)...");
//     vTaskDelay(5000 / portTICK_PERIOD_MS);

//     bool diagnostic_is_ok = gpio_get_level(CONFIG_EXAMPLE_GPIO_DIAGNOSTIC);

//     gpio_reset_pin(CONFIG_EXAMPLE_GPIO_DIAGNOSTIC);
//     return diagnostic_is_ok;
// }

// void app_main(void)
// {
//     ESP_LOGI(TAG, "OTA example app_main start");

//  const esp_app_desc_t *desc = esp_app_get_description();//获取并打印当前固件的版本信息
//     ESP_LOGI(TAG, "version: %s", desc->version);

//     uint8_t sha_256[HASH_LEN] = { 0 };
//     esp_partition_t partition;

//     // get sha256 digest for the partition table
//     partition.address   = ESP_PARTITION_TABLE_OFFSET;
//     partition.size      = ESP_PARTITION_TABLE_MAX_LEN;
//     partition.type      = ESP_PARTITION_TYPE_DATA;
//     esp_partition_get_sha256(&partition, sha_256);
//     print_sha256(sha_256, "SHA-256 for the partition table: ");

//     // get sha256 digest for bootloader
//     partition.address   = ESP_BOOTLOADER_OFFSET;
//     partition.size      = ESP_PARTITION_TABLE_OFFSET;
//     partition.type      = ESP_PARTITION_TYPE_APP;
//     esp_partition_get_sha256(&partition, sha_256);
//     print_sha256(sha_256, "SHA-256 for bootloader: ");

//     // get sha256 digest for running partition
//     esp_partition_get_sha256(esp_ota_get_running_partition(), sha_256);
//     print_sha256(sha_256, "SHA-256 for current firmware: ");

//     const esp_partition_t *running = esp_ota_get_running_partition();
//     esp_ota_img_states_t ota_state;
//     if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
//         if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
//             // run diagnostic function ...
//             bool diagnostic_is_ok = diagnostic();
//             if (diagnostic_is_ok) {
//                 ESP_LOGI(TAG, "Diagnostics completed successfully! Continuing execution ...");
//                 esp_ota_mark_app_valid_cancel_rollback();
//             } else {
//                 ESP_LOGE(TAG, "Diagnostics failed! Start rollback to the previous version ...");
//                 esp_ota_mark_app_invalid_rollback_and_reboot();
//             }
//         }
//     }

//     // Initialize NVS.
//     esp_err_t err = nvs_flash_init();
//     if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
//         // OTA app partition table has a smaller NVS partition size than the non-OTA
//         // partition table. This size mismatch may cause NVS initialization to fail.
//         // If this happens, we erase NVS partition and initialize NVS again.
//         ESP_ERROR_CHECK(nvs_flash_erase());
//         err = nvs_flash_init();
//     }
//     ESP_ERROR_CHECK( err );

//     ESP_ERROR_CHECK(esp_netif_init());
//     ESP_ERROR_CHECK(esp_event_loop_create_default());

//     /* This helper function configures Wi-Fi or Ethernet, as selected in menuconfig.
//      * Read "Establishing Wi-Fi or Ethernet Connection" section in
//      * examples/protocols/README.md for more information about this function.
//      */
//     ESP_ERROR_CHECK(example_connect());

// #if CONFIG_EXAMPLE_CONNECT_WIFI
//     /* Ensure to disable any WiFi power save mode, this allows best throughput
//      * and hence timings for overall OTA operation.
//      */
//     esp_wifi_set_ps(WIFI_PS_NONE);
// #endif // CONFIG_EXAMPLE_CONNECT_WIFI

//     xTaskCreate(&ota_example_task, "ota_example_task", 8192, NULL, 5, NULL);
// }


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h> // For toupper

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

// --- OTA 相关的额外头文件 ---
#include "esp_ota_ops.h"
#include "esp_app_format.h"
#include "esp_http_client.h"
#include "esp_flash_partitions.h"
#include "esp_partition.h"
#include "errno.h"
#include "protocol_examples_common.h" // 通常用于示例中的 Wi-Fi 连接帮助函数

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
#define BUZZER_ON_DURATION_MS pdMS_TO_TICKS(200) // 蜂鸣器鸣叫时长 (200毫秒)
#define BUZZER_OFF_DURATION_MS pdMS_TO_TICKS(800) // 蜂鸣器间隔时长 (800毫秒)

// --- Global Flag for Drone Detection ---
// 用于指示是否检测到无人机信号的全局标志
static volatile bool drone_detected_flag = false;
// 用于记录最后一次检测到无人机信号的时间
static TickType_t last_drone_detection_tick = 0;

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
// MODIFIED FUNCTION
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
    const TickType_t DETECTION_TIMEOUT_MS = pdMS_TO_TICKS(3000); // 检测到无人机信号的超时时间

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

// --- OTA 相关定义和函数 ---
#define BUFFSIZE 1024
#define HASH_LEN 32 /* SHA-256 digest length */

extern const uint8_t server_cert_pem_start[] asm("_binary_ca_cert_pem_start");
// extern const uint8_t server_cert_pem_end[] asm("_binary_ca_cert_pem_end"); // 实际上在大多数情况下，你只需要 start

#define OTA_URL_SIZE 256

static void http_cleanup(esp_http_client_handle_t client) {
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
}

static void __attribute__((noreturn)) task_fatal_error(void) {
    ESP_LOGE(TAG, "Exiting task due to fatal error...");
    (void)vTaskDelete(NULL);

    while (1) {
        ;
    }
}

static void print_sha256 (const uint8_t *image_hash, const char *label) {
    char hash_print[HASH_LEN * 2 + 1];
    hash_print[HASH_LEN * 2] = 0;
    for (int i = 0; i < HASH_LEN; ++i) {
        sprintf(&hash_print[i * 2], "%02x", image_hash[i]);
    }
    ESP_LOGI(TAG, "%s: %s", label, hash_print);
}

static void infinite_loop(void) {
    int i = 0;
    ESP_LOGI(TAG, "When a new firmware is available on the server, press the reset button to download it");
    while(1) {
        ESP_LOGI(TAG, "Waiting for a new firmware ... %d", ++i);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}

static void ota_example_task(void *pvParameter) {
    esp_err_t err;
    esp_ota_handle_t update_handle = 0 ;
    const esp_partition_t *update_partition = NULL;

    ESP_LOGI(TAG, "Starting OTA example task");

    const esp_partition_t *configured = esp_ota_get_boot_partition();
    const esp_partition_t *running = esp_ota_get_running_partition();

    if (configured != running) {
        ESP_LOGW(TAG, "Configured OTA boot partition at offset 0x%08"PRIx32", but running from offset 0x%08"PRIx32,
                     configured->address, running->address);
        ESP_LOGW(TAG, "(This can happen if either the OTA boot data or preferred boot image become corrupted somehow.)");
    }
    ESP_LOGI(TAG, "Running partition type %d subtype %d (offset 0x%08"PRIx32")",
              running->type, running->subtype, running->address);

    esp_http_client_config_t config = {
        .url = CONFIG_EXAMPLE_FIRMWARE_UPG_URL, // 这个宏需要在 menuconfig 中配置
        .cert_pem = (char *)server_cert_pem_start,
        .timeout_ms = CONFIG_EXAMPLE_OTA_RECV_TIMEOUT, // 这个宏也需要在 menuconfig 中配置
        .keep_alive_enable = true,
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
        ESP_LOGE(TAG, "Configuration mismatch: wrong firmware upgrade image url");
        abort();
    }
#endif

#ifdef CONFIG_EXAMPLE_SKIP_COMMON_NAME_CHECK
    config.skip_cert_common_name_check = true;
#endif

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to initialise HTTP connection");
        task_fatal_error();
    }
    err = esp_http_client_open(client, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open HTTP connection: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        task_fatal_error();
    }
    esp_http_client_fetch_headers(client);

    update_partition = esp_ota_get_next_update_partition(NULL);
    assert(update_partition != NULL);
    ESP_LOGI(TAG, "Writing to partition subtype %d at offset 0x%"PRIx32,
             update_partition->subtype, update_partition->address);

    int binary_file_length = 0;
    /*deal with all receive packet*/
    bool image_header_was_checked = false;
    // OTA 写入数据缓冲区
    char ota_write_data[BUFFSIZE + 1] = { 0 };

    while (1) {
        int data_read = esp_http_client_read(client, ota_write_data, BUFFSIZE);
        if (data_read < 0) {
            ESP_LOGE(TAG, "Error: SSL data read error");
            http_cleanup(client);
            task_fatal_error();
        } else if (data_read > 0) {
            if (image_header_was_checked == false) {
                esp_app_desc_t new_app_info;
                if (data_read > sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t)) {
                    // check current version with downloading
                    memcpy(&new_app_info, &ota_write_data[sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t)], sizeof(esp_app_desc_t));
                    ESP_LOGI(TAG, "New firmware version: %s", new_app_info.version);

                    esp_app_desc_t running_app_info;
                    if (esp_ota_get_partition_description(running, &running_app_info) == ESP_OK) {
                        ESP_LOGI(TAG, "Running firmware version: %s", running_app_info.version);
                    }

                    const esp_partition_t* last_invalid_app = esp_ota_get_last_invalid_partition();
                    esp_app_desc_t invalid_app_info;
                    if (esp_ota_get_partition_description(last_invalid_app, &invalid_app_info) == ESP_OK) {
                        ESP_LOGI(TAG, "Last invalid firmware version: %s", invalid_app_info.version);
                    }

                    // check current version with last invalid partition
                    if (last_invalid_app != NULL) {
                        if (memcmp(invalid_app_info.version, new_app_info.version, sizeof(new_app_info.version)) == 0) {
                            ESP_LOGW(TAG, "New version is the same as invalid version.");
                            ESP_LOGW(TAG, "Previously, there was an attempt to launch the firmware with %s version, but it failed.", invalid_app_info.version);
                            ESP_LOGW(TAG, "The firmware has been rolled back to the previous version.");
                            http_cleanup(client);
                            infinite_loop(); // 如果是无效版本，则进入无限等待
                        }
                    }
#ifndef CONFIG_EXAMPLE_SKIP_VERSION_CHECK
                    if (memcmp(new_app_info.version, running_app_info.version, sizeof(new_app_info.version)) == 0) {
                        ESP_LOGW(TAG, "Current running version is the same as a new. We will not continue the update.");
                        http_cleanup(client);
                        infinite_loop(); // 如果版本相同，则进入无限等待
                    }
#endif

                    image_header_was_checked = true;

                    err = esp_ota_begin(update_partition, OTA_WITH_SEQUENTIAL_WRITES, &update_handle);
                    if (err != ESP_OK) {
                        ESP_LOGE(TAG, "esp_ota_begin failed (%s)", esp_err_to_name(err));
                        http_cleanup(client);
                        esp_ota_abort(update_handle);
                        task_fatal_error();
                    }
                    ESP_LOGI(TAG, "esp_ota_begin succeeded");
                } else {
                    ESP_LOGE(TAG, "received package is not fit len");
                    http_cleanup(client);
                    esp_ota_abort(update_handle);
                    task_fatal_error();
                }
            }
            err = esp_ota_write( update_handle, (const void *)ota_write_data, data_read);
            if (err != ESP_OK) {
                http_cleanup(client);
                esp_ota_abort(update_handle);
                task_fatal_error();
            }
            binary_file_length += data_read;
            ESP_LOGD(TAG, "Written image length %d", binary_file_length);
        } else if (data_read == 0) {
            /*
             * As esp_http_client_read never returns negative error code, we rely on
             * `errno` to check for underlying transport connectivity closure if any
             */
            if (errno == ECONNRESET || errno == ENOTCONN) {
                ESP_LOGE(TAG, "Connection closed, errno = %d", errno);
                break;
            }
            if (esp_http_client_is_complete_data_received(client) == true) {
                ESP_LOGI(TAG, "Connection closed");
                break;
            }
        }
    }
    ESP_LOGI(TAG, "Total Write binary data length: %d", binary_file_length);
    if (esp_http_client_is_complete_data_received(client) != true) {
        ESP_LOGE(TAG, "Error in receiving complete file");
        http_cleanup(client);
        esp_ota_abort(update_handle);
        task_fatal_error();
    }

    err = esp_ota_end(update_handle);
    if (err != ESP_OK) {
        if (err == ESP_ERR_OTA_VALIDATE_FAILED) {
            ESP_LOGE(TAG, "Image validation failed, image is corrupted");
        } else {
            ESP_LOGE(TAG, "esp_ota_end failed (%s)!", esp_err_to_name(err));
        }
        http_cleanup(client);
        task_fatal_error();
    }

    err = esp_ota_set_boot_partition(update_partition);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_set_boot_partition failed (%s)!", esp_err_to_name(err));
        http_cleanup(client);
        task_fatal_error();
    }
    ESP_LOGI(TAG, "Prepare to restart system!");
    esp_restart();
    // 任务在重启后不会继续执行，所以不需要 vTaskDelete(NULL)
}

static bool diagnostic(void) {
    gpio_config_t io_conf;
    io_conf.intr_type    = GPIO_INTR_DISABLE;
    io_conf.mode         = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << CONFIG_EXAMPLE_GPIO_DIAGNOSTIC); // 这个宏需要在 menuconfig 中配置
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en   = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);

    ESP_LOGI(TAG, "Diagnostics (5 sec)...");
    vTaskDelay(5000 / portTICK_PERIOD_MS);

    bool diagnostic_is_ok = gpio_get_level(CONFIG_EXAMPLE_GPIO_DIAGNOSTIC);

    gpio_reset_pin(CONFIG_EXAMPLE_GPIO_DIAGNOSTIC);
    return diagnostic_is_ok;
}

// --- UART Initialization ---
//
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
    // FIX: Missing closing parenthesis and semicolon here.
    ESP_ERROR_CHECK(uart_param_config(FORWARD_UART_NUM, &forward_uart_config)); // Corrected line
    ESP_ERROR_CHECK(uart_set_pin(FORWARD_UART_NUM, FORWARD_UART_TX_PIN, FORWARD_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(TAG, "Forwarding UART%d driver installed for TX on GPIO%d", FORWARD_UART_NUM, FORWARD_UART_TX_PIN);
}
// --- Main Application ---
void app_main(void) {
    ESP_LOGI(TAG, "ESP32-S3 Drone Detection Combo Application Starting...");

    // 初始化 NVS - 这是 OTA 和 Wi-Fi 的必要步骤
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* OTA 相关：检查是否有待验证的固件并执行诊断 */
    const esp_app_desc_t *desc = esp_app_get_description();
    ESP_LOGI(TAG, "Current firmware version: %s", desc->version);

    uint8_t sha_256[HASH_LEN] = { 0 };
    esp_partition_t partition;

    partition.address    = ESP_PARTITION_TABLE_OFFSET;
    partition.size       = ESP_PARTITION_TABLE_MAX_LEN;
    partition.type       = ESP_PARTITION_TYPE_DATA;
    esp_partition_get_sha256(&partition, sha_256);
    print_sha256(sha_256, "SHA-256 for the partition table: ");

    partition.address    = ESP_BOOTLOADER_OFFSET;
    partition.size       = ESP_PARTITION_TABLE_OFFSET;
    partition.type       = ESP_PARTITION_TYPE_APP;
    esp_partition_get_sha256(&partition, sha_256);
    print_sha256(sha_256, "SHA-256 for bootloader: ");

    esp_partition_get_sha256(esp_ota_get_running_partition(), sha_256);
    print_sha256(sha_256, "SHA-256 for current firmware: ");

    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t ota_state;
    if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
        if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
            bool diagnostic_is_ok = diagnostic(); // 执行诊断
            if (diagnostic_is_ok) {
                ESP_LOGI(TAG, "Diagnostics completed successfully! Continuing execution ...");
                esp_ota_mark_app_valid_cancel_rollback();
            } else {
                ESP_LOGE(TAG, "Diagnostics failed! Start rollback to the previous version ...");
                esp_ota_mark_app_invalid_rollback_and_reboot();
            }
        }
    }
    /* OTA 相关部分结束 */


    // 正常初始化无人机检测功能
    init_uarts(); // 初始化 UART

    // 初始化 Wi-Fi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL)); // 初始设置为 NULL，以便进入混杂模式
    ESP_ERROR_CHECK(esp_wifi_start());

    // 创建 Wi-Fi 数据包队列
    pkt_queue = xQueueCreate(64, sizeof(pkt_item_t));
    if (!pkt_queue) {
        ESP_LOGE(TAG, "Failed to create packet queue for Wi-Fi sniffer");
        return;
    }

    // 设置 Wi-Fi 混杂模式
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(sniffer_cb));

    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT // 只捕获管理帧（信标帧位于其中）
    };
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

    // 初始化蜂鸣器 GPIO
    buzzer_init();

    // 创建所有必要的任务
    xTaskCreate(uart2_rx_task, "uart2_rx_task", 4096, NULL, 12, NULL);
    xTaskCreate(sniffer_task, "sniffer_task", 8192, NULL, 10, NULL);
    xTaskCreate(channel_hop_task, "channel_hop", 2048, NULL, 5, NULL);
    xTaskCreate(buzzer_control_task, "buzzer_control_task", 2048, NULL, 6, NULL); // 创建蜂鸣器控制任务

    /* OTA 相关：连接 Wi-Fi 并启动 OTA 任务 */
    ESP_ERROR_CHECK(example_connect()); // 连接到 Wi-Fi

#if CONFIG_EXAMPLE_CONNECT_WIFI
    /* 确保禁用任何 Wi-Fi 省电模式，这有助于 OTA 操作获得最佳吞吐量和时序。 */
    esp_wifi_set_ps(WIFI_PS_NONE);
#endif // CONFIG_EXAMPLE_CONNECT_WIFI

    xTaskCreate(&ota_example_task, "ota_example_task", 8192, NULL, 5, NULL); // 启动 OTA 任务
}