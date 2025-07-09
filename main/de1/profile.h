#pragma once
#include <stdbool.h>
#include "sdcard/sd_card.h"

#define PROFILES_DIR MOUNT_POINT "/profiles"
#define MAX_PROFILES 256

typedef struct
{
    char name[64];
    char filename[256];
    bool isSelected;
} profile_t;

esp_err_t init_profiles();
esp_err_t read_profiles();