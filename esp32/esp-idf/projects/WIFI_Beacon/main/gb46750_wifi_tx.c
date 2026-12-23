#include "gb46750_wifi_tx.h"

#include "gb46750_config.h"

#if GB46750_TX_TRANSPORT == GB46750_TRANSPORT_WIFI

#include <string.h>

#include "esp_event.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "remote_id_protocol.h"

static const char *TAG = "gb46750_wifi_tx";

static wifi_config_t ap_config = {
    .ap = {
        .ssid = GB46750_WIFI_SSID,
        .ssid_len = 0,
        .channel = GB46750_WIFI_PRIMARY_CHANNEL,
        .password = "",
        .max_connection = 1,
        .authmode = WIFI_AUTH_OPEN,
        .beacon_interval = 100,
    }};

static esp_err_t send_beacon(uint8_t channel)
{
    uint8_t frame[384];
    uint8_t vendor_ie[128];
    size_t position = 0;
    size_t vendor_ie_len = 0;
    uint8_t ap_mac[6];
    ESP_RETURN_ON_ERROR(esp_wifi_get_mac(WIFI_IF_AP, ap_mac), TAG, "read AP MAC");
    ESP_RETURN_ON_ERROR(remote_id_build_wifi_vendor_ie(vendor_ie, sizeof(vendor_ie), &vendor_ie_len),
                        TAG, "build %s WiFi vendor IE", remote_id_protocol_name());

    frame[position++] = 0x80;
    frame[position++] = 0x00;
    frame[position++] = 0x00;
    frame[position++] = 0x00;
    memset(frame + position, 0xFF, 6); position += 6;
    memcpy(frame + position, ap_mac, 6); position += 6;
    memcpy(frame + position, ap_mac, 6); position += 6;
    frame[position++] = 0x00;
    frame[position++] = 0x00;

    memset(frame + position, 0, 8); position += 8;
    frame[position++] = 0x64;
    frame[position++] = 0x00;
    frame[position++] = 0x11;
    frame[position++] = 0x04;

    size_t ssid_len = strlen(GB46750_WIFI_SSID);
    frame[position++] = 0x00;
    frame[position++] = (uint8_t)ssid_len;
    memcpy(frame + position, GB46750_WIFI_SSID, ssid_len); position += ssid_len;

    frame[position++] = 0x03;
    frame[position++] = 0x01;
    frame[position++] = channel;

    static const uint8_t rates[] = {0x82, 0x84, 0x8B, 0x96, 0x0C, 0x12, 0x18, 0x24};
    frame[position++] = 0x01;
    frame[position++] = sizeof(rates);
    memcpy(frame + position, rates, sizeof(rates)); position += sizeof(rates);

    memcpy(frame + position, vendor_ie, vendor_ie_len); position += vendor_ie_len;

    esp_err_t result = esp_wifi_80211_tx(WIFI_IF_AP, frame, position, true);
    if (result == ESP_OK)
    {
        ESP_LOGI(TAG, "%s WiFi Beacon sent: frame=%u vendor_ie=%u channel=%d",
                 remote_id_protocol_name(), (unsigned)position, (unsigned)vendor_ie_len, channel);
    }
    return result;
}

static void wifi_tx_task(void *argument)
{
    vTaskDelay(pdMS_TO_TICKS(1000));
    while (true)
    {
        esp_err_t result = send_beacon(GB46750_WIFI_PRIMARY_CHANNEL);
        if (result != ESP_OK)
        {
            ESP_LOGE(TAG, "Beacon send failed: %s", esp_err_to_name(result));
        }
        vTaskDelay(pdMS_TO_TICKS(GB46750_WIFI_INTERVAL_MS));
    }
}

esp_err_t gb46750_wifi_tx_start(void)
{
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "init netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "create event loop");
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init_config), TAG, "init WiFi");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "set WiFi storage");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP), TAG, "set AP mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &ap_config), TAG, "set AP config");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start WiFi");

    if (xTaskCreate(wifi_tx_task, "gb46750_wifi_tx", 3072, NULL, 5, NULL) != pdPASS)
    {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

#else

esp_err_t gb46750_wifi_tx_start(void)
{
    return ESP_ERR_NOT_SUPPORTED;
}

#endif
