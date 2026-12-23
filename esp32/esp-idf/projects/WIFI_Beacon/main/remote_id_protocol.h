#ifndef REMOTE_ID_PROTOCOL_H
#define REMOTE_ID_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

const char *remote_id_protocol_name(void);
esp_err_t remote_id_build_wifi_vendor_ie(uint8_t *buffer, size_t capacity, size_t *out_len);

#endif
