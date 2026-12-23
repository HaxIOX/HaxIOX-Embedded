#ifndef SD_CARD_H
#define SD_CARD_H

#include "esp_err.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
esp_err_t sd_card_init(void);
bool sd_card_is_mounted(void);
void sd_card_deinit(void);
esp_err_t save_photo_to_sd(const uint8_t *jpg_data, size_t jpg_size);
uint32_t get_photo_counter(void);
void increment_photo_counter(void);

#endif // SD_CARD_H
