#pragma once
#include <string.h>
#include <sys/unistd.h>
#include <sys/stat.h>
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/i2c.h"
#include "../hardware.h"

// Maximum character size for file operations
#define EXAMPLE_MAX_CHAR_SIZE 64

// Mount point for the SD card
#define MOUNT_POINT "/sdcard"

// Function prototypes for initializing and testing SD card functions
esp_err_t sd_card_init();
esp_err_t sd_card_test();
esp_err_t list_directory(const char *path, const char *extension, void filename_cb(char * filename));
esp_err_t close_sdcard();
