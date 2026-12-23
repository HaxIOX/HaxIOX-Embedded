#ifndef OPEN_DRONE_ID_ADAPTER_H
#define OPEN_DRONE_ID_ADAPTER_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#include "gb46750_encoder.h"

#define OPEN_DRONE_ID_BLE_LEGACY_ADV_LEN 31

typedef enum
{
    OPEN_DRONE_ID_MESSAGE_LOCATION = 0,
    OPEN_DRONE_ID_MESSAGE_BASIC_ID,
    OPEN_DRONE_ID_MESSAGE_SYSTEM,
    OPEN_DRONE_ID_MESSAGE_OPERATOR_ID,
    OPEN_DRONE_ID_MESSAGE_COUNT,
} open_drone_id_message_t;

esp_err_t open_drone_id_build_ble_legacy_adv(const gb46750_data_t *data,
                                              open_drone_id_message_t message,
                                              uint8_t counter,
                                              uint8_t *buffer,
                                              size_t capacity,
                                              size_t *out_len);
esp_err_t open_drone_id_build_wifi_vendor_ie(const gb46750_data_t *data,
                                             uint8_t counter,
                                             uint8_t *buffer,
                                             size_t capacity,
                                             size_t *out_len);
esp_err_t open_drone_id_validate_ble_legacy_messages(const gb46750_data_t *data);
const char *open_drone_id_message_name(open_drone_id_message_t message);

#endif
