#include <string.h>
#include "profile.h"
#include "../ui/profile_selection.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "cJSON.h"

static char *TAG = "profile";
profile_t *profiles;
static int profile_idx = 0;

esp_err_t init_profiles()
{
    profiles = heap_caps_malloc(sizeof(profile_t) * MAX_PROFILES, MALLOC_CAP_SPIRAM);
    if (profiles == NULL)
    {
        return ESP_ERR_NO_MEM;
    }
    strcpy(profiles[1].filename, "sdf");
    return ESP_OK;
}

void destroy_profiles()
{
    heap_caps_free(profiles);
}

esp_err_t handle_filename_cb(char *fn)
{
    char file_path[MAX_FILE_NAME_LEN] = {0};
    snprintf(file_path, MAX_FILE_NAME_LEN, "%s/%s", PROFILES_DIR, fn);

    char *content = read_file_to_string(file_path);
    if (content == NULL)
    {
        ESP_LOGE(TAG, "Failed to read file: %s", file_path);
        return ESP_FAIL;
    }

    cJSON *profile_json = cJSON_Parse(content);
    if (profile_json == NULL)
    {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL)
        {
            ESP_LOGE(TAG, "JSON Parse Error: %s", error_ptr);
        }
        return ESP_FAIL;
    }

    cJSON *title_item = cJSON_GetObjectItem(profile_json, "title");
    char *title = cJSON_GetStringValue(title_item);
    if (title != NULL)
    {
        ESP_LOGI(TAG, "Profile Title: %s", title);
        strcpy(profiles[profile_idx].filename, fn);
        strcpy(profiles[profile_idx].name, title);
        add_profile_name(profiles[profile_idx].name);
        profile_idx++;
    }
    heap_caps_free(content);

    return ESP_OK;
}

esp_err_t read_profiles()
{
    esp_err_t ret = list_directory(PROFILES_DIR, ".json", handle_filename_cb);
    return ret;
}