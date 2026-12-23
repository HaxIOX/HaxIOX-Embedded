#ifndef GB46750_ENCODER_H
#define GB46750_ENCODER_H

#include <stddef.h>
#include <stdint.h>

#define GB46750_PACKET_MAX_LEN 206
#define GB46750_BASE_PACKET_LEN 78

#define GB46750_UNKNOWN_COORDINATE INT32_MIN
#define GB46750_UNKNOWN_ALTITUDE_CM INT32_MIN
#define GB46750_UNKNOWN_SPEED_CMS UINT32_MAX
#define GB46750_UNKNOWN_TIMESTAMP_MS UINT64_MAX

typedef struct
{
    char unique_product_id[21];
    char registration_mark[9];
    uint8_t operation_category;
    uint8_t aircraft_class;
    uint8_t control_station_position_type;
    int32_t control_station_longitude_e7;
    int32_t control_station_latitude_e7;
    int32_t control_station_altitude_cm;
    int32_t aircraft_longitude_e7;
    int32_t aircraft_latitude_e7;
    uint16_t track_angle_decideg;
    uint32_t ground_speed_cms;
    int32_t relative_altitude_cm;
    int32_t vertical_speed_cms;
    int32_t geodetic_altitude_cm;
    int32_t pressure_altitude_cm;
    uint8_t operation_status;
    uint8_t coordinate_system;
    uint8_t horizontal_accuracy;
    uint8_t vertical_accuracy;
    uint8_t speed_accuracy;
    uint64_t timestamp_ms;
    uint8_t timestamp_accuracy;
} gb46750_data_t;

const gb46750_data_t *gb46750_default_data(void);
size_t gb46750_encode(const gb46750_data_t *data, uint8_t *buffer, size_t capacity);

#endif