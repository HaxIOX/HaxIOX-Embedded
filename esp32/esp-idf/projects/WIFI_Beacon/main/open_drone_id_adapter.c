#include "open_drone_id_adapter.h"

#include <limits.h>
#include <string.h>

#include "opendroneid.h"

#define OPEN_DRONE_ID_EPOCH_2019_MS 1546300800000ULL
#define OPEN_DRONE_ID_WIFI_VENDOR_IE_PROTOCOL_VERSION 1U
#define OPEN_DRONE_ID_WIFI_VENDOR_IE_MESSAGE_COUNT 3U

_Static_assert(sizeof(ODID_Message_encoded) == ODID_MESSAGE_SIZE,
               "OpenDroneID encoded messages must be 25 bytes");

static void copy_text(char *destination, size_t capacity, const char *source)
{
    memset(destination, 0, capacity);
    size_t length = strnlen(source, capacity);
    memcpy(destination, source, length);
}

static ODID_uatype_t map_aircraft_type(uint8_t aircraft_class)
{
    return aircraft_class <= ODID_UATYPE_OTHER
               ? (ODID_uatype_t)aircraft_class
               : ODID_UATYPE_OTHER;
}

static ODID_status_t map_operation_status(uint8_t operation_status)
{
    return operation_status <= ODID_STATUS_REMOTE_ID_SYSTEM_FAILURE
               ? (ODID_status_t)operation_status
               : ODID_STATUS_UNDECLARED;
}

static float timestamp_seconds_after_hour(uint64_t timestamp_ms)
{
    if (timestamp_ms == GB46750_UNKNOWN_TIMESTAMP_MS)
    {
        return INV_TIMESTAMP;
    }
    return (float)(timestamp_ms % 3600000ULL) / 1000.0f;
}

static uint32_t timestamp_seconds_since_2019(uint64_t timestamp_ms)
{
    if (timestamp_ms == GB46750_UNKNOWN_TIMESTAMP_MS || timestamp_ms < OPEN_DRONE_ID_EPOCH_2019_MS)
    {
        return 0;
    }

    uint64_t seconds = (timestamp_ms - OPEN_DRONE_ID_EPOCH_2019_MS) / 1000ULL;
    return seconds <= UINT32_MAX ? (uint32_t)seconds : UINT32_MAX;
}

static int encode_basic_id(const gb46750_data_t *data, ODID_Message_encoded *encoded)
{
    ODID_BasicID_data basic_id;
    odid_initBasicIDData(&basic_id);
    basic_id.IDType = ODID_IDTYPE_SERIAL_NUMBER;
    basic_id.UAType = map_aircraft_type(data->aircraft_class);
    copy_text(basic_id.UASID, sizeof(basic_id.UASID), data->unique_product_id);
    return encodeBasicIDMessage(&encoded->basicId, &basic_id);
}

static int encode_location(const gb46750_data_t *data, ODID_Message_encoded *encoded)
{
    ODID_Location_data location;
    odid_initLocationData(&location);
    location.Status = map_operation_status(data->operation_status);
    location.Direction = (float)data->track_angle_decideg / 10.0f;
    location.SpeedHorizontal = (float)data->ground_speed_cms / 100.0f;
    location.SpeedVertical = (float)data->vertical_speed_cms / 100.0f;
    location.Latitude = (double)data->aircraft_latitude_e7 / 10000000.0;
    location.Longitude = (double)data->aircraft_longitude_e7 / 10000000.0;
    location.AltitudeBaro = (float)data->pressure_altitude_cm / 100.0f;
    location.AltitudeGeo = (float)data->geodetic_altitude_cm / 100.0f;
    location.HeightType = ODID_HEIGHT_REF_OVER_TAKEOFF;
    location.Height = (float)data->relative_altitude_cm / 100.0f;
    location.HorizAccuracy = data->horizontal_accuracy <= ODID_HOR_ACC_1_METER
                                 ? (ODID_Horizontal_accuracy_t)data->horizontal_accuracy
                                 : ODID_HOR_ACC_UNKNOWN;
    location.VertAccuracy = data->vertical_accuracy <= ODID_VER_ACC_1_METER
                                ? (ODID_Vertical_accuracy_t)data->vertical_accuracy
                                : ODID_VER_ACC_UNKNOWN;
    location.BaroAccuracy = location.VertAccuracy;
    location.SpeedAccuracy = data->speed_accuracy <= ODID_SPEED_ACC_0_3_METERS_PER_SECOND
                                 ? (ODID_Speed_accuracy_t)data->speed_accuracy
                                 : ODID_SPEED_ACC_UNKNOWN;
    location.TSAccuracy = data->timestamp_accuracy <= ODID_TIME_ACC_1_5_SECOND
                              ? (ODID_Timestamp_accuracy_t)data->timestamp_accuracy
                              : ODID_TIME_ACC_UNKNOWN;
    location.TimeStamp = timestamp_seconds_after_hour(data->timestamp_ms);
    return encodeLocationMessage(&encoded->location, &location);
}

static int encode_system(const gb46750_data_t *data, ODID_Message_encoded *encoded)
{
    ODID_System_data system;
    odid_initSystemData(&system);
    system.OperatorLocationType = data->control_station_position_type == 1
                                      ? ODID_OPERATOR_LOCATION_TYPE_LIVE_GNSS
                                      : ODID_OPERATOR_LOCATION_TYPE_TAKEOFF;
    system.OperatorLatitude = (double)data->control_station_latitude_e7 / 10000000.0;
    system.OperatorLongitude = (double)data->control_station_longitude_e7 / 10000000.0;
    system.OperatorAltitudeGeo = (float)data->control_station_altitude_cm / 100.0f;
    system.Timestamp = timestamp_seconds_since_2019(data->timestamp_ms);
    return encodeSystemMessage(&encoded->system, &system);
}

static int encode_operator_id(const gb46750_data_t *data, ODID_Message_encoded *encoded)
{
    ODID_OperatorID_data operator_id;
    odid_initOperatorIDData(&operator_id);
    operator_id.OperatorIdType = ODID_OPERATOR_ID;
    copy_text(operator_id.OperatorId, sizeof(operator_id.OperatorId), data->registration_mark);
    return encodeOperatorIDMessage(&encoded->operatorId, &operator_id);
}

static int encode_message(const gb46750_data_t *data,
                          open_drone_id_message_t message,
                          ODID_Message_encoded *encoded)
{
    memset(encoded, 0, sizeof(*encoded));
    switch (message)
    {
    case OPEN_DRONE_ID_MESSAGE_LOCATION:
        return encode_location(data, encoded);
    case OPEN_DRONE_ID_MESSAGE_BASIC_ID:
        return encode_basic_id(data, encoded);
    case OPEN_DRONE_ID_MESSAGE_SYSTEM:
        return encode_system(data, encoded);
    case OPEN_DRONE_ID_MESSAGE_OPERATOR_ID:
        return encode_operator_id(data, encoded);
    default:
        return ODID_FAIL;
    }
}

static ODID_messagetype_t expected_message_type(open_drone_id_message_t message)
{
    static const ODID_messagetype_t types[OPEN_DRONE_ID_MESSAGE_COUNT] = {
        ODID_MESSAGETYPE_LOCATION,
        ODID_MESSAGETYPE_BASIC_ID,
        ODID_MESSAGETYPE_SYSTEM,
        ODID_MESSAGETYPE_OPERATOR_ID,
    };
    return message < OPEN_DRONE_ID_MESSAGE_COUNT ? types[message] : ODID_MESSAGETYPE_INVALID;
}

static void override_protocol_version(uint8_t *encoded_message)
{
    encoded_message[0] = (uint8_t)((encoded_message[0] & 0xF0U) |
                                   OPEN_DRONE_ID_WIFI_VENDOR_IE_PROTOCOL_VERSION);
}

esp_err_t open_drone_id_build_ble_legacy_adv(const gb46750_data_t *data,
                                              open_drone_id_message_t message,
                                              uint8_t counter,
                                              uint8_t *buffer,
                                              size_t capacity,
                                              size_t *out_len)
{
    if (data == NULL || buffer == NULL || out_len == NULL || message >= OPEN_DRONE_ID_MESSAGE_COUNT)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (capacity < OPEN_DRONE_ID_BLE_LEGACY_ADV_LEN)
    {
        return ESP_ERR_INVALID_SIZE;
    }

    ODID_Message_encoded encoded;
    if (encode_message(data, message, &encoded) != ODID_SUCCESS)
    {
        return ESP_ERR_INVALID_STATE;
    }

    static const uint8_t astm_header[] = {0x1E, 0x16, 0xFA, 0xFF, 0x0D};
    memcpy(buffer, astm_header, sizeof(astm_header));
    buffer[sizeof(astm_header)] = counter;
    memcpy(buffer + sizeof(astm_header) + 1, encoded.rawData, sizeof(encoded.rawData));
    *out_len = OPEN_DRONE_ID_BLE_LEGACY_ADV_LEN;
    return ESP_OK;
}

esp_err_t open_drone_id_build_wifi_vendor_ie(const gb46750_data_t *data,
                                             uint8_t counter,
                                             uint8_t *buffer,
                                             size_t capacity,
                                             size_t *out_len)
{
    static const size_t vendor_ie_len =
        2U + 3U + 1U + 1U + 3U + OPEN_DRONE_ID_WIFI_VENDOR_IE_MESSAGE_COUNT * ODID_MESSAGE_SIZE;
    ODID_Message_encoded messages[OPEN_DRONE_ID_WIFI_VENDOR_IE_MESSAGE_COUNT];

    if (data == NULL || buffer == NULL || out_len == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (capacity < vendor_ie_len)
    {
        return ESP_ERR_INVALID_SIZE;
    }

    if (encode_basic_id(data, &messages[0]) != ODID_SUCCESS ||
        encode_location(data, &messages[1]) != ODID_SUCCESS ||
        encode_system(data, &messages[2]) != ODID_SUCCESS)
    {
        return ESP_ERR_INVALID_STATE;
    }

    for (size_t index = 0; index < OPEN_DRONE_ID_WIFI_VENDOR_IE_MESSAGE_COUNT; ++index)
    {
        override_protocol_version(messages[index].rawData);
    }

    buffer[0] = 0xDD;
    buffer[1] = (uint8_t)(vendor_ie_len - 2U);
    buffer[2] = 0xFA;
    buffer[3] = 0x0B;
    buffer[4] = 0xBC;
    buffer[5] = 0x0D;
    buffer[6] = counter;
    buffer[7] = (uint8_t)(0xF0U | OPEN_DRONE_ID_WIFI_VENDOR_IE_PROTOCOL_VERSION);
    buffer[8] = ODID_MESSAGE_SIZE;
    buffer[9] = OPEN_DRONE_ID_WIFI_VENDOR_IE_MESSAGE_COUNT;
    memcpy(buffer + 10U, messages, OPEN_DRONE_ID_WIFI_VENDOR_IE_MESSAGE_COUNT * ODID_MESSAGE_SIZE);

    *out_len = vendor_ie_len;
    return ESP_OK;
}

esp_err_t open_drone_id_validate_ble_legacy_messages(const gb46750_data_t *data)
{
    uint8_t buffer[OPEN_DRONE_ID_BLE_LEGACY_ADV_LEN];
    for (open_drone_id_message_t message = OPEN_DRONE_ID_MESSAGE_LOCATION;
         message < OPEN_DRONE_ID_MESSAGE_COUNT;
         ++message)
    {
        size_t length = 0;
        esp_err_t result = open_drone_id_build_ble_legacy_adv(data, message, 0, buffer, sizeof(buffer), &length);
        if (result != ESP_OK || length != sizeof(buffer) ||
            buffer[0] != 0x1E || buffer[1] != 0x16 ||
            buffer[2] != 0xFA || buffer[3] != 0xFF || buffer[4] != 0x0D ||
            decodeMessageType(buffer[6]) != expected_message_type(message))
        {
            return ESP_ERR_INVALID_RESPONSE;
        }
    }
    return ESP_OK;
}

const char *open_drone_id_message_name(open_drone_id_message_t message)
{
    static const char *names[OPEN_DRONE_ID_MESSAGE_COUNT] = {
        "Location",
        "Basic ID",
        "System",
        "Operator ID",
    };
    return message < OPEN_DRONE_ID_MESSAGE_COUNT ? names[message] : "Unknown";
}
