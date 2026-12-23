#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "gb46750_config.h"
#include "gb46750_wifi_tx.h"
#include "open_drone_id_ble_tx.h"
#include "remote_id_protocol.h"

static const char *TAG = "gb46750_tx";

void app_main(void)
{
    esp_err_t result = nvs_flash_init();
    if (result == ESP_ERR_NVS_NO_FREE_PAGES || result == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        result = nvs_flash_init();
    }
    ESP_ERROR_CHECK(result);

#if GB46750_TX_TRANSPORT == GB46750_TRANSPORT_WIFI
    ESP_LOGI(TAG, "Starting %s transmitter in WiFi 2.4 GHz mode", remote_id_protocol_name());
    ESP_ERROR_CHECK(gb46750_wifi_tx_start());
#elif GB46750_TX_TRANSPORT == GB46750_TRANSPORT_BLE
    ESP_LOGI(TAG, "Starting OpenDroneID transmitter in BLE 4 legacy advertising mode");
    ESP_ERROR_CHECK(open_drone_id_ble_tx_start());
#endif
}
