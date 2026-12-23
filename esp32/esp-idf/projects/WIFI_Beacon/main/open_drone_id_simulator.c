#include "open_drone_id_simulator.h"

#include <math.h>

#define PI 3.14159265358979323846
#define EARTH_RADIUS_M 6378137.0
#define DEGREES_E7_PER_RADIAN (180.0 * 10000000.0 / PI)
#define TRACK_RADIUS_M 500.0

#define ALTITUDE_PERIOD_MS 20000ULL
#define ALTITUDE_HALF_PERIOD_MS (ALTITUDE_PERIOD_MS / 2ULL)
#define ALTITUDE_PHASE_OFFSET_MS 5000ULL
#define ALTITUDE_MIN_CM 3000
#define ALTITUDE_MAX_CM 4000
#define ALTITUDE_RATE_CM_S 100

void open_drone_id_simulator_sample(uint64_t elapsed_ms, gb46750_data_t *data)
{
    const gb46750_data_t *base = gb46750_default_data();
    *data = *base;

    double speed_mps = (double)data->ground_speed_cms / 100.0;
    double distance_m = speed_mps * ((double)elapsed_ms / 1000.0);
    double phase = fmod(distance_m / TRACK_RADIUS_M, 2.0 * PI);
    double base_latitude_rad = ((double)base->aircraft_latitude_e7 / 10000000.0) * PI / 180.0;
    double north_m = TRACK_RADIUS_M * (1.0 - cos(phase));
    double east_m = TRACK_RADIUS_M * sin(phase);

    data->aircraft_latitude_e7 +=
        (int32_t)llround(north_m * DEGREES_E7_PER_RADIAN / EARTH_RADIUS_M);
    data->aircraft_longitude_e7 +=
        (int32_t)llround(east_m * DEGREES_E7_PER_RADIAN /
                         (EARTH_RADIUS_M * cos(base_latitude_rad)));

    double heading_deg = 90.0 - phase * 180.0 / PI;
    if (heading_deg < 0.0)
    {
        heading_deg += 360.0;
    }
    data->track_angle_decideg = (uint16_t)lround(heading_deg * 10.0);

    uint64_t altitude_phase_ms =
        (elapsed_ms + ALTITUDE_PHASE_OFFSET_MS) % ALTITUDE_PERIOD_MS;
    int32_t relative_altitude_cm;
    if (altitude_phase_ms < ALTITUDE_HALF_PERIOD_MS)
    {
        relative_altitude_cm = ALTITUDE_MIN_CM +
                               (int32_t)(altitude_phase_ms / 10ULL);
        data->vertical_speed_cms = ALTITUDE_RATE_CM_S;
    }
    else
    {
        relative_altitude_cm = ALTITUDE_MAX_CM -
                               (int32_t)((altitude_phase_ms - ALTITUDE_HALF_PERIOD_MS) / 10ULL);
        data->vertical_speed_cms = -ALTITUDE_RATE_CM_S;
    }

    int32_t altitude_delta_cm = relative_altitude_cm - base->relative_altitude_cm;
    data->relative_altitude_cm = relative_altitude_cm;
    data->geodetic_altitude_cm += altitude_delta_cm;
    data->pressure_altitude_cm += altitude_delta_cm;
    data->timestamp_ms += elapsed_ms;
}
