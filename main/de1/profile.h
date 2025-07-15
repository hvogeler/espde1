#pragma once
#include <stdbool.h>
#include "sdcard/util.h"

#define PROFILES_DIR MOUNT_POINT "/profiles"
#define MAX_PROFILES 100
// #define MAX_SELECTED_PROFILES 6
#define MAX_PROFILE_NAME_LEN 64
#define MAX_FILENAME_LEN 256

typedef struct
{
    char name[MAX_PROFILE_NAME_LEN];
    char filename[MAX_FILENAME_LEN];
    bool isSelected;
    char *content;
} profile_t;

void profiles_destroy(void);
esp_err_t profiles_init(void);
esp_err_t profiles_load();
profile_t *profiles_get_profile(int idx);
void profiles_set_selected(int idx, bool value);
int *profiles_get_selected(int *count);
void profiles_write_selected_profiles_file();
