#ifndef OPEN_DRONE_ID_SIMULATOR_H
#define OPEN_DRONE_ID_SIMULATOR_H

#include <stdint.h>

#include "gb46750_encoder.h"

void open_drone_id_simulator_sample(uint64_t elapsed_ms, gb46750_data_t *data);

#endif
