#pragma once
#include <stdbool.h>
#include "profile_content.h"
#include "sdcard/util.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define PROFILES_DIR MOUNT_POINT "/profiles"
#define MAX_PROFILES 100
#define MAX_SELECTED_PROFILES 5
#define MAX_PROFILE_NAME_LEN 64
#define MAX_FILENAME_LEN 256

    typedef struct
    {
        char name[MAX_PROFILE_NAME_LEN];
        char filename[MAX_FILENAME_LEN];
        bool isSelected;
        bool isActive;
        char *content;
    } profile_t;

    void profiles_destroy(void);
    esp_err_t profiles_init(void);
    esp_err_t profiles_load();
    profile_t *profiles_get_profile(int idx);
    void profiles_set_selected(int idx, bool value);
    int *profiles_get_selected(int *count);
    profile_t *profiles_get_active_profile();
    void profiles_set_active_profile(int active_profile_idx);
    bool is_valid_profile_id(int profile_id_to_check);
    profile_content_t *profiles_get_active_profile_content();
    bool profiles_lock(int timeout_ms);
    void profiles_unlock();
    esp_err_t profiles_save_active_profile();
    void profiles_mark_active_profile_content_as_mutated();

#ifdef __cplusplus
}
#endif
