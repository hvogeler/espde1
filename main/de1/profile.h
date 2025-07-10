#pragma once
#include <stdbool.h>
#include "sdcard/sd_card.h"

#define PROFILES_DIR MOUNT_POINT "/profiles"
#define MAX_PROFILES 100
#define MAX_PROFILE_NAME_LEN 64
#define MAX_FILENAME_LEN 256

typedef struct
{
    char name[MAX_PROFILE_NAME_LEN];
    char filename[MAX_FILENAME_LEN];
    bool isSelected;
    char *content;
} profile_t;

esp_err_t init_profiles();
esp_err_t read_profiles();
profile_t *get_profile(int idx);
void set_selected(int idx, bool value);