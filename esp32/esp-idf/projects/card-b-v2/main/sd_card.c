#include "sd_card.h"
#include "config.h"
#include <stdio.h>
#include <inttypes.h>
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"

static const char *TAG = "SD_CARD";

static sdmmc_card_t *sd_card = NULL;
static bool sd_card_mounted = false;
static uint32_t photo_counter = 0;

esp_err_t sd_card_init(void)
{
    if (sd_card_mounted) {
        ESP_LOGI(TAG, "SD card already mounted");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Starting SD card initialization");

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_PROBING;

    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config.cd = SDMMC_SLOT_NO_CD;
    slot_config.wp = SDMMC_SLOT_NO_WP;
    slot_config.width = 1;
    slot_config.clk = 39;
    slot_config.cmd = 40;
    slot_config.d0 = 38;
    slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    esp_err_t ret = esp_vfs_fat_sdmmc_mount(SD_MOUNT_POINT, &host,
                                            &slot_config, &mount_config, &sd_card);

    if (ret == ESP_OK) {
        sd_card_mounted = true;
        ESP_LOGI(TAG, "SD card mounted successfully");
        sdmmc_card_print_info(stdout, sd_card);
    } else {
        ESP_LOGE(TAG, "Failed to mount SD card: %s", esp_err_to_name(ret));
    }

    return ret;
}

bool sd_card_is_mounted(void)
{
    return sd_card_mounted;
}

void sd_card_deinit(void)
{
    if (sd_card_mounted) {
        esp_vfs_fat_sdcard_unmount(SD_MOUNT_POINT, sd_card);
        sd_card_mounted = false;
        sd_card = NULL;
        ESP_LOGI(TAG, "SD card unmounted");
    }
}

esp_err_t save_photo_to_sd(const uint8_t *jpg_data, size_t jpg_size)
{
    if (!sd_card_is_mounted()) {
        ESP_LOGE(TAG, "SD card not mounted");
        return ESP_FAIL;
    }

    photo_counter++;
    char filepath[64];
    snprintf(filepath, sizeof(filepath), "%s/photo_%04" PRIu32 ".jpg",
             SD_MOUNT_POINT, photo_counter);

    FILE *file = fopen(filepath, "wb");
    if (!file) {
        ESP_LOGE(TAG, "Cannot create file: %s", filepath);
        return ESP_FAIL;
    }

    size_t written = fwrite(jpg_data, 1, jpg_size, file);
    fclose(file);

    if (written == jpg_size) {
        ESP_LOGI(TAG, "Photo saved: %s (%zu bytes)", filepath, jpg_size);
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Write failed: %zu/%zu bytes", written, jpg_size);
        remove(filepath);
        return ESP_FAIL;
    }
}

uint32_t get_photo_counter(void)
{
    return photo_counter;
}

void increment_photo_counter(void)
{
    photo_counter++;
}
