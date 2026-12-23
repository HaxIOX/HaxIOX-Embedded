#include "remote_id_protocol.h"

#include <stdbool.h>
#include <string.h>

#include "esp_timer.h"
#include "gb46750_config.h"
#include "open_drone_id_simulator.h"
#if GB_REMOTE_ID_PROTOCOL == GB_REMOTE_ID_PROTOCOL_42590
#include "open_drone_id_adapter.h"
#endif

static bool simulation_started;
static int64_t simulation_start_us;

static void sample_simulated_data(gb46750_data_t *data)
{
    int64_t now_us = esp_timer_get_time();
    if (!simulation_started)
    {
        simulation_start_us = now_us;
        simulation_started = true;
    }

    open_drone_id_simulator_sample((uint64_t)(now_us - simulation_start_us) / 1000ULL, data);
}

#if GB_REMOTE_ID_PROTOCOL == GB_REMOTE_ID_PROTOCOL_42590
static uint8_t gb42590_send_counter;

static esp_err_t build_gb42590_wifi_vendor_ie(uint8_t *buffer, size_t capacity, size_t *out_len)
{
    gb46750_data_t simulated_data;
    sample_simulated_data(&simulated_data);
    return open_drone_id_build_wifi_vendor_ie(&simulated_data, gb42590_send_counter++,
                                              buffer, capacity, out_len);
}
#endif

#if GB_REMOTE_ID_PROTOCOL == GB_REMOTE_ID_PROTOCOL_46750
static esp_err_t build_gb46750_wifi_vendor_ie(uint8_t *buffer, size_t capacity, size_t *out_len)
{
    uint8_t packet[GB46750_PACKET_MAX_LEN];
    gb46750_data_t simulated_data;
    sample_simulated_data(&simulated_data);
    size_t packet_len = gb46750_encode(&simulated_data, packet, sizeof(packet));
    size_t vendor_ie_len = packet_len + 5;

    if (packet_len == 0)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (capacity < vendor_ie_len)
    {
        return ESP_ERR_INVALID_SIZE;
    }

    buffer[0] = 0xDD;
    buffer[1] = (uint8_t)(packet_len + 3);
    buffer[2] = 0x00;
    buffer[3] = 0x00;
    buffer[4] = 0x00;
    memcpy(buffer + 5, packet, packet_len);

    *out_len = vendor_ie_len;
    return ESP_OK;
}

#endif

const char *remote_id_protocol_name(void)
{
#if GB_REMOTE_ID_PROTOCOL == GB_REMOTE_ID_PROTOCOL_42590
    return "GB 42590";
#else
    return "GB 46750-2025";
#endif
}

esp_err_t remote_id_build_wifi_vendor_ie(uint8_t *buffer, size_t capacity, size_t *out_len)
{
    if (buffer == NULL || out_len == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

#if GB_REMOTE_ID_PROTOCOL == GB_REMOTE_ID_PROTOCOL_42590
    return build_gb42590_wifi_vendor_ie(buffer, capacity, out_len);
#else
    return build_gb46750_wifi_vendor_ie(buffer, capacity, out_len);
#endif
}
