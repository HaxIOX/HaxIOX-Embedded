#include "gb46750_encoder.h"

#include <stdbool.h>
#include <limits.h>
#include <string.h>

#define GB46750_DATA_TYPE 0xFF
#define GB46750_VERSION_1_0 0x20
#define GB46750_CONTENT_LEN 72

static const gb46750_data_t default_data = {
    .unique_product_id = "1581F895C24CW007TEST",
    .registration_mark = "UAS00001",
    .operation_category = 1,
    .aircraft_class = 1,
    .control_station_position_type = 1,
    .control_station_longitude_e7 = 1216429000,
    .control_station_latitude_e7 = 389210000,
    .control_station_altitude_cm = 4500,
    .aircraft_longitude_e7 = 1216447000,
    .aircraft_latitude_e7 = 389222000,
    .track_angle_decideg = 900,
    .ground_speed_cms = 520,
    .relative_altitude_cm = 3500,
    .vertical_speed_cms = 150,
    .geodetic_altitude_cm = 8000,
    .pressure_altitude_cm = 7600,
    .operation_status = 2,
    .coordinate_system = 0,
    .horizontal_accuracy = 11,
    .vertical_accuracy = 5,
    .speed_accuracy = 3,
    .timestamp_ms = 1735689600123ULL,
    .timestamp_accuracy = 5,
};

static void write_u16_le(uint8_t *output, uint16_t value)
{
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8);
}

static void write_u32_le(uint8_t *output, uint32_t value)
{
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8);
    output[2] = (uint8_t)(value >> 16);
    output[3] = (uint8_t)(value >> 24);
}

static void write_u48_le(uint8_t *output, uint64_t value)
{
    for (size_t index = 0; index < 6; ++index)
    {
        output[index] = (uint8_t)(value >> (index * 8));
    }
}

static void write_coordinate(uint8_t *output, int32_t value)
{
    write_u32_le(output, value == GB46750_UNKNOWN_COORDINATE ? UINT32_MAX : (uint32_t)value);
}

static void write_ascii(uint8_t *output, size_t length, const char *text)
{
    memset(output, 0, length);
    size_t text_length = strnlen(text, length);
    memcpy(output, text, text_length);
}

static uint16_t encode_altitude_cm(int32_t altitude_cm, int32_t offset_m)
{
    if (altitude_cm == GB46750_UNKNOWN_ALTITUDE_CM)
    {
        return 0;
    }

    int64_t encoded = ((int64_t)altitude_cm + (int64_t)offset_m * 100) / 50;
    if (encoded <= 0 || encoded > UINT16_MAX)
    {
        return 0;
    }
    return (uint16_t)encoded;
}

static uint16_t encode_scaled_tenth(uint32_t value, uint32_t divisor)
{
    if (value == GB46750_UNKNOWN_SPEED_CMS)
    {
        return UINT16_MAX;
    }

    uint32_t encoded = value / divisor;
    return encoded < UINT16_MAX ? (uint16_t)encoded : UINT16_MAX;
}

static uint8_t encode_vertical_speed(int32_t speed_cms)
{
    if (speed_cms == INT32_MIN)
    {
        return UINT8_MAX;
    }

    bool descending = speed_cms < 0;
    uint32_t magnitude = descending ? (uint32_t)(-(int64_t)speed_cms) : (uint32_t)speed_cms;
    uint32_t encoded = magnitude / 50;
    if (encoded > 127)
    {
        encoded = 127;
    }
    return (uint8_t)(encoded | (descending ? 0x80 : 0));
}

const gb46750_data_t *gb46750_default_data(void)
{
    return &default_data;
}

size_t gb46750_encode(const gb46750_data_t *data, uint8_t *buffer, size_t capacity)
{
    if (data == NULL || buffer == NULL || capacity < GB46750_BASE_PACKET_LEN)
    {
        return 0;
    }

    size_t position = 0;
    buffer[position++] = GB46750_DATA_TYPE;
    buffer[position++] = GB46750_VERSION_1_0;
    buffer[position++] = GB46750_CONTENT_LEN;
    buffer[position++] = 0xFF;
    buffer[position++] = 0xFF;
    buffer[position++] = 0xFE;

    write_ascii(buffer + position, 20, data->unique_product_id); position += 20;
    write_ascii(buffer + position, 8, data->registration_mark); position += 8;
    buffer[position++] = data->operation_category;
    buffer[position++] = data->aircraft_class;
    buffer[position++] = data->control_station_position_type;
    write_coordinate(buffer + position, data->control_station_longitude_e7); position += 4;
    write_coordinate(buffer + position, data->control_station_latitude_e7); position += 4;
    write_u16_le(buffer + position, encode_altitude_cm(data->control_station_altitude_cm, 1000)); position += 2;
    write_coordinate(buffer + position, data->aircraft_longitude_e7); position += 4;
    write_coordinate(buffer + position, data->aircraft_latitude_e7); position += 4;
    write_u16_le(buffer + position, data->track_angle_decideg <= 3599 ? data->track_angle_decideg : UINT16_MAX); position += 2;
    write_u16_le(buffer + position, encode_scaled_tenth(data->ground_speed_cms, 10)); position += 2;
    write_u16_le(buffer + position, encode_altitude_cm(data->relative_altitude_cm, 9000)); position += 2;
    buffer[position++] = encode_vertical_speed(data->vertical_speed_cms);
    write_u16_le(buffer + position, encode_altitude_cm(data->geodetic_altitude_cm, 1000)); position += 2;
    write_u16_le(buffer + position, encode_altitude_cm(data->pressure_altitude_cm, 1000)); position += 2;
    buffer[position++] = data->operation_status;
    buffer[position++] = data->coordinate_system;
    buffer[position++] = data->horizontal_accuracy;
    buffer[position++] = data->vertical_accuracy;
    buffer[position++] = data->speed_accuracy;
    uint64_t timestamp = data->timestamp_ms == GB46750_UNKNOWN_TIMESTAMP_MS || data->timestamp_ms > 0xFFFFFFFFFFFFULL
                             ? 0
                             : data->timestamp_ms;
    write_u48_le(buffer + position, timestamp); position += 6;
    buffer[position++] = data->timestamp_accuracy;

    return position;
}
