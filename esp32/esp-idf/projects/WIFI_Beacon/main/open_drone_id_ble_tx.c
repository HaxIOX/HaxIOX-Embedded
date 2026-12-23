#include "open_drone_id_ble_tx.h"

#include "gb46750_config.h"

#if GB46750_TX_TRANSPORT == GB46750_TRANSPORT_BLE

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#include "gb46750_encoder.h"
#include "open_drone_id_adapter.h"
#include "open_drone_id_simulator.h"

static const char *TAG = "open_drone_id_ble";
static uint8_t own_address_type;
static uint8_t message_counters[OPEN_DRONE_ID_MESSAGE_COUNT];
static TaskHandle_t update_task_handle;
static int64_t simulation_start_us;

static int gap_event(struct ble_gap_event *event, void *argument)
{
    if (event->type == BLE_GAP_EVENT_ADV_COMPLETE)
    {
        ESP_LOGW(TAG, "BLE legacy advertising stopped, reason=%d", event->adv_complete.reason);
    }
    return 0;
}

static int set_advertising_data(open_drone_id_message_t message)
{
    uint8_t advertising_data[OPEN_DRONE_ID_BLE_LEGACY_ADV_LEN];
    size_t advertising_len = 0;
    uint64_t elapsed_seconds = (uint64_t)(esp_timer_get_time() - simulation_start_us) / 1000000ULL;
    gb46750_data_t simulated_data;
    open_drone_id_simulator_sample(elapsed_seconds * 1000ULL, &simulated_data);
    esp_err_t build_result = open_drone_id_build_ble_legacy_adv(
        &simulated_data, message, message_counters[message]++,
        advertising_data, sizeof(advertising_data), &advertising_len);
    if (build_result != ESP_OK)
    {
        return BLE_HS_EINVAL;
    }

    struct os_mbuf *buffer = os_msys_get_pkthdr(advertising_len, 0);
    if (buffer == NULL)
    {
        return BLE_HS_ENOMEM;
    }
    int result = os_mbuf_append(buffer, advertising_data, advertising_len);
    if (result != 0)
    {
        os_mbuf_free_chain(buffer);
        return result;
    }
    return ble_gap_ext_adv_set_data(0, buffer);
}

static void advertising_update_task(void *argument)
{
    open_drone_id_message_t message = OPEN_DRONE_ID_MESSAGE_LOCATION;
    TickType_t last_wake_time = xTaskGetTickCount();

    while (true)
    {
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(OPEN_DRONE_ID_BLE_MESSAGE_UPDATE_MS));
        message = (open_drone_id_message_t)((message + 1) % OPEN_DRONE_ID_MESSAGE_COUNT);
        int result = set_advertising_data(message);
        if (result != 0)
        {
            ESP_LOGE(TAG, "Advertising data update failed for %s: %d",
                     open_drone_id_message_name(message), result);
            break;
        }
    }

    update_task_handle = NULL;
    vTaskDelete(NULL);
}

static int start_legacy_advertising(void)
{
    gb46750_data_t initial_data;
    open_drone_id_simulator_sample(0, &initial_data);
    esp_err_t validation_result = open_drone_id_validate_ble_legacy_messages(&initial_data);
    if (validation_result != ESP_OK)
    {
        ESP_LOGE(TAG, "OpenDroneID BLE payload validation failed: %s", esp_err_to_name(validation_result));
        return BLE_HS_EINVAL;
    }

    simulation_start_us = esp_timer_get_time();

    struct ble_gap_ext_adv_params parameters;
    memset(&parameters, 0, sizeof(parameters));
    parameters.legacy_pdu = 1;
    parameters.own_addr_type = own_address_type;
    parameters.primary_phy = BLE_HCI_LE_PHY_1M;
    parameters.secondary_phy = BLE_HCI_LE_PHY_1M;
    parameters.itvl_min = OPEN_DRONE_ID_BLE_ADV_INTERVAL_MIN;
    parameters.itvl_max = OPEN_DRONE_ID_BLE_ADV_INTERVAL_MAX;

    int result = ble_gap_ext_adv_configure(0, &parameters, NULL, gap_event, NULL);
    if (result != 0)
    {
        return result;
    }
    result = set_advertising_data(OPEN_DRONE_ID_MESSAGE_LOCATION);
    if (result != 0)
    {
        return result;
    }
    result = ble_gap_ext_adv_start(0, 0, 0);
    if (result != 0)
    {
        return result;
    }

    if (xTaskCreate(advertising_update_task, "odid_ble_update", 3072, NULL, 5, &update_task_handle) != pdPASS)
    {
        ble_gap_ext_adv_stop(0);
        return BLE_HS_ENOMEM;
    }

    ESP_LOGI(TAG, "OpenDroneID BLE 4 legacy advertising started: payload=%u update=%ums messages=%u",
             OPEN_DRONE_ID_BLE_LEGACY_ADV_LEN,
             OPEN_DRONE_ID_BLE_MESSAGE_UPDATE_MS,
             OPEN_DRONE_ID_MESSAGE_COUNT);
    ESP_LOGI(TAG, "Simulation active: data_update=1000ms altitude=30..40m track_period=60s");
    return 0;
}

static void on_sync(void)
{
    int result = ble_hs_util_ensure_addr(0);
    if (result != 0)
    {
        ESP_LOGE(TAG, "No BLE identity address: %d", result);
        return;
    }
    result = ble_hs_id_infer_auto(0, &own_address_type);
    if (result != 0)
    {
        ESP_LOGE(TAG, "Address type inference failed: %d", result);
        return;
    }
    result = start_legacy_advertising();
    if (result != 0)
    {
        ESP_LOGE(TAG, "BLE legacy advertising start failed: %d", result);
    }
}

static void host_task(void *argument)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

esp_err_t open_drone_id_ble_tx_start(void)
{
#if !CONFIG_BT_ENABLED || !CONFIG_BT_NIMBLE_ENABLED || !CONFIG_BT_NIMBLE_EXT_ADV
    ESP_LOGE(TAG, "Enable CONFIG_BT_ENABLED, CONFIG_BT_NIMBLE_ENABLED and CONFIG_BT_NIMBLE_EXT_ADV");
    return ESP_ERR_NOT_SUPPORTED;
#else
    esp_err_t result = nimble_port_init();
    if (result != ESP_OK)
    {
        return result;
    }
    ble_hs_cfg.sync_cb = on_sync;
    nimble_port_freertos_init(host_task);
    return ESP_OK;
#endif
}

#else

esp_err_t open_drone_id_ble_tx_start(void)
{
    return ESP_ERR_NOT_SUPPORTED;
}

#endif
