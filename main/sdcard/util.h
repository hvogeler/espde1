#pragma once
#include <string.h>
#include <sys/unistd.h>
#include <sys/stat.h>
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/i2c.h"
#include "../hardware.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define MAX_FILE_NAME_LEN 256
#define MAX_FILE_PATH_LEN 256

// Mount point for the SD card
#define MOUNT_POINT "/sdcard"

    // Function prototypes for initializing and testing SD card functions
    esp_err_t sd_card_init();
    char *read_file_to_string(const char *filename);
    esp_err_t list_directory(const char *path, const char *extension, esp_err_t filename_cb(char *filename));
    char **list_directory2(const char *path, const char *extension, int *file_count);
    esp_err_t close_sdcard();
    esp_err_t write_file(const char *path, char *data);

#ifdef __cplusplus
}
#endif
