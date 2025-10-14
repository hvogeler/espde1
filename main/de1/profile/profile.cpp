#include <string.h>
#include "profile.h"

extern "C"
{
#include "../../sdcard/worker.h"
}

#include "../../ui/profile_selection.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "cJSON.h"
#include "esp_err.h"
#include "../machine/de1_machine.h"
#include "../shot/de1_shot_settings.h"
#include "../shot/de1_shot_frame.h"
#include "../shot/de1_shot_desc.h"
#include "../machine/shot_info_simulator.h"
#include "global_constants.h"
#include "ui/brew_screen/state_pane.h"
#include "esp_lvgl_port.h"

// #include "esp_heap_trace.h"

static char *TAG = "profile";
static profile_t *profiles = NULL;
static int last_profile_idx = -1;
static SemaphoreHandle_t profile_mutex = NULL;

static profile_content_t *active_pc = NULL;
static bool is_profile_content_mutated = false;

static char *SELECTED_PROFILES_FILE = MOUNT_POINT "/selprof.dat";

extern QueueHandle_t sd_cmdq;
extern QueueHandle_t sd_respq;

static bool is_selected(char *profile, char **selected_profiles, int selected_profiles_count);
static void profiles_set_active_profile_content(char *content);
static void profiles_deactivate_all();
static esp_err_t make_profile_entry(char *fn, char **selected_profiles, int selected_profiles_count);
static void profiles_write_selected_profiles_file();
static int read_selected_profiles_file(char **selected_profiles);
static bool is_selected(char *profile, char **selected_profiles, int selected_profiles_count);
static int compare_by_name(const void *a, const void *b);
static void sort_profiles();
static void add_profiles_to_ui();

bool profiles_lock(int timeout_ms)
{
    if (xSemaphoreTake(profile_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(TAG, "lock refused");
        return false;
    }
}

void profiles_unlock()
{
    xSemaphoreGive(profile_mutex);
}

esp_err_t profiles_init()
{
    if (profiles != NULL)
    {
        profiles_destroy();
    }
    profiles = static_cast<profile_t *>(heap_caps_calloc(MAX_PROFILES, sizeof(profile_t), MALLOC_CAP_SPIRAM));
    if (profiles == NULL)
    {
        return ESP_ERR_NO_MEM;
    }
    if (profile_mutex == NULL)
    {
        profile_mutex = xSemaphoreCreateMutex();
    }
    last_profile_idx = -1;
    return ESP_OK;
}

void profiles_destroy()
{
    if (profiles == NULL)
    {
        return;
    }

    for (int i = 0; i < last_profile_idx; i++)
    {
        if (profiles[i].content != NULL)
        {
            heap_caps_free(profiles[i].content);
        }
    }
    if (profiles != NULL)
    {
        heap_caps_free(profiles);
    }
    profiles = NULL;
    last_profile_idx = -1;
}

bool is_valid_profile_id(int profile_id_to_check)
{
    if (profile_id_to_check >= 0 && profile_id_to_check <= last_profile_idx)
    {
        return true;
    }
    return false;
}

profile_t *profiles_get_profile(int idx)
{
    if (idx > last_profile_idx)
    {
        return NULL;
    }

    profile_t *ret = &(profiles[idx]);
    return ret;
}

void profiles_set_selected(int idx, bool value)
{
    if (idx > last_profile_idx)
    {
        return;
    }

    profiles[idx].isSelected = value;
    // if the active profile is de-selected make sure to select one
    if (!value && profiles[idx].isActive)
    {
        pc_delete(&active_pc);
        profiles_set_active_profile(idx);
    }

    profiles_write_selected_profiles_file();
}

// caller must free returned pointer
int *profiles_get_selected(int *count)
{
    int *profile_indexes = NULL;
    int profiles_found_count = 0;
    for (int i = 0; i < last_profile_idx; i++)
    {
        if (profiles[i].isSelected)
        {
            profiles_found_count++;
        }
    }
    if (profiles_found_count > 0)
    {
        profile_indexes = static_cast<int *>(heap_caps_calloc(profiles_found_count, sizeof(int), MALLOC_CAP_SPIRAM));
        int found_idx = 0;
        for (int i = 0; i < last_profile_idx; i++)
        {
            if (profiles[i].isSelected)
            {
                profile_indexes[found_idx++] = i;
            }
        }
    }
    *count = profiles_found_count;
    return profile_indexes;
}

esp_err_t profiles_load()
{
    sd_response_t sd_resp;
    if (worker_list_dir(PROFILES_DIR, &sd_resp) == ESP_FAIL)
    {
        ESP_LOGE(TAG, "error worker_list_dir(): %s", sd_resp.data == NULL ? "unknown reason" : (char *)sd_resp.data);
        if (sd_resp.data != NULL)
        {
            heap_caps_free(sd_resp.data);
        }
        return ESP_FAIL;
    }

    char *selected_profiles[MAX_SELECTED_PROFILES];
    int selected_profiles_count = read_selected_profiles_file(selected_profiles);

    char **profile_names = (char **)sd_resp.data;
    if (profile_names)
    {
        // bool is_active_profile_set = false;
        for (int i = 0; i < sd_resp.data_len; i++)
        {
            make_profile_entry(profile_names[i], selected_profiles, selected_profiles_count);
            if (selected_profiles_count > 0 && *selected_profiles[0] == i)
            {
                profiles_set_active_profile(i);
            }
            heap_caps_free(profile_names[i]);
        }
        heap_caps_free(profile_names);
    }

    sort_profiles();
    add_profiles_to_ui();

    return ESP_OK;
}

profile_t *profiles_get_active_profile()
{
    for (int i = 0; i <= last_profile_idx; i++)
    {
        if (profiles[i].isActive)
        {
            return &profiles[i];
        }
    }
    return NULL;
}

void profile_send(profile_t *prof)
{
    ESP_LOGI(TAG, "Sending profile %s to de1", prof->name);

    cJSON *pc_json = pc_json_from_str(prof->content);
    profile_content_t *pc = pc_from_json(pc_json);

    de1_read_shot_settings();
    de1_shot_settings_t shot_settings;
    de1_shot_settings_new(&shot_settings);
    de1_send_shot_settings(&shot_settings); // BLE 0xA00B
    vTaskDelay(pdMS_TO_TICKS(100));
    de1_read_shot_settings();

    // Make and send shot description header
    de1_shot_desc_t shot_desc;
    shot_desc_init(&shot_desc);
    shot_desc_set_frame_count(&shot_desc, pc->step_count);
    shot_desc_set_preinfuse_frame_count(&shot_desc, 0);
    shot_desc_set_min_pressure(&shot_desc, 0);
    shot_desc_set_max_flow(&shot_desc, 6);
    de1_send_shot_desc(&shot_desc); // BLE 0xA00F
    vTaskDelay(pdMS_TO_TICKS(100));

#if SIMULATE_SHOT_INFO
    sim_init();
    sim_set_shot_desc(pc->step_count);
#endif

    // Make and send shot frames
    // FrameToWrite 4 FrameLen 0.0 Temp 0.0 Flag 0 MaxVol 0 TriggerVal 0.0 SetVal 0.0 (FLAGS: 0)
    for (int i = 0; i < pc->step_count; i++)
    {
        de1_shot_frame_t frame;
        de1_shot_frame_new(&frame, i, pc->steps[i]);
        de1_send_shot_frame(&frame); // BLE 0xA010
#if SIMULATE_SHOT_INFO
        sim_add_frame(&frame, i);
#endif
    }
    de1_shot_frame_t null_frame = makeNullFrame(pc->step_count);
    de1_send_shot_frame(&null_frame);
    vTaskDelay(pdMS_TO_TICKS(100));

    heap_caps_free(pc);

#if SIMULATE_SHOT_INFO
    esp_err_t ret = sim_run();
#endif
}

void profiles_set_active_profile(int active_profile_idx)
{
    if (active_pc && is_profile_content_mutated)
    {
        ESP_LOGI(TAG, "Active profile content mutated, saving it before switching");
        profiles_save_active_profile();
        is_profile_content_mutated = false;
    }

    int selected_idxs_count = 0;
    int *selected_idxs = profiles_get_selected(&selected_idxs_count);
    if (selected_idxs)
    {
        profiles_deactivate_all();
        bool is_active_profile_set = false;
        for (int i = 0; i < selected_idxs_count; i++)
        {
            profile_t *prof = &(profiles[selected_idxs[i]]);

            if (prof != NULL)
            {
                if (selected_idxs[i] == active_profile_idx)
                {
                    prof->isActive = true;
                    profiles_set_active_profile_content(prof->content);
                    is_active_profile_set = true;
                    profile_send(prof);
                }
            }
        }
        if (!is_active_profile_set)
        {
            profile_t *prof = &(profiles[selected_idxs[0]]);
            if (prof)
            {
                profiles_set_active_profile_content(prof->content);
                prof->isActive = true;
            }
        }
        heap_caps_free(selected_idxs);
    }
}

profile_content_t *profiles_get_active_profile_content()
{
    return active_pc;
}

// void profiles_update_content(int profile_id, profile_content_t *content)
// {
//     profile_t *prof = profiles_get_profile(profile_id);
// }

// ------------------------------------------------------------
// Static functions
// ------------------------------------------------------------
static void profiles_set_active_profile_content(char *content)
{
    if (active_pc)
    {
        pc_delete(&active_pc);
    }
    if (content == NULL)
    {
        active_pc = NULL;
        return;
    }

    cJSON *pc_obj = pc_json_from_str(content);
    active_pc = pc_from_json(pc_obj);
    pc_dump(active_pc);
}

static void profiles_deactivate_all()
{
    for (int i = 0; i < last_profile_idx; i++)
    {
        profiles[i].isActive = false;
    }
    pc_delete(&active_pc);
}

static esp_err_t make_profile_entry(char *fn, char **selected_profiles, int selected_profiles_count)
{
    if (profiles == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    if (last_profile_idx >= MAX_PROFILES - 1)
    {
        return ESP_FAIL;
    }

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
        // ESP_LOGI(TAG, "Profile Title: %s", title);
        last_profile_idx++;
        strcpy(profiles[last_profile_idx].filename, fn);
        strcpy(profiles[last_profile_idx].name, title);
        profiles[last_profile_idx].content = static_cast<char *>(heap_caps_calloc(strlen(content) + 1, sizeof(char), MALLOC_CAP_SPIRAM));
        strcpy(profiles[last_profile_idx].content, content);
        profiles[last_profile_idx].isSelected = is_selected(title, selected_profiles, selected_profiles_count);
    }
    cJSON_Delete(title_item);

    heap_caps_free(content);
    return ESP_OK;
}

static void profiles_write_selected_profiles_file()
{
    int count = 0;
    int *selected_profile_idxs = profiles_get_selected(&count);
    int buf_siz = 0;
    for (int i = 0; i < count; i++)
    {
        profile_t *prof = profiles_get_profile(selected_profile_idxs[i]);
        if (prof != NULL)
        {
            buf_siz += (strlen(prof->name) + 1);
        }
    }
    ESP_LOGI(TAG, "We got %d selected profiles with a necessary buf_siz of %d", count, buf_siz);
    char *buf = static_cast<char *>(heap_caps_calloc(buf_siz + 1, sizeof(char), MALLOC_CAP_SPIRAM));
    char temp_name[MAX_PROFILE_NAME_LEN + 1] = {0};
    esp_err_t ret;
    sd_response_t sd_resp;
    if (!buf)
    {
        ESP_LOGE(TAG, "Can not allocate memory for selected profiles list");
        goto finally;
    }

    for (int i = 0; i < count; i++)
    {
        profile_t *prof = profiles_get_profile(selected_profile_idxs[i]);
        if (prof != NULL)
        {
            snprintf(temp_name, MAX_PROFILE_NAME_LEN + 1, "%s\n", prof->name);
            strcat(buf, temp_name);
        }
    }

    ret = worker_write(SELECTED_PROFILES_FILE, buf, buf_siz, &sd_resp);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "error worker_write(): %s", sd_resp.data == NULL ? "unknown reason" : (char *)sd_resp.data);
    }

finally:
    if (sd_resp.data != NULL)
    {
        heap_caps_free(sd_resp.data);
    }

    if (buf)
    {
        heap_caps_free(buf);
        buf = NULL;
    }
    if (selected_profile_idxs)
    {
        heap_caps_free(selected_profile_idxs);
        selected_profile_idxs = NULL;
    }
}

static int read_selected_profiles_file(char **selected_profiles)
{
    sd_response_t sd_resp;
    esp_err_t ret = worker_read(SELECTED_PROFILES_FILE, &sd_resp);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Reading Selected Files failed");
        return 0;
    }

    int count = 0;
    if (sd_resp.data != NULL)
    {
        char *token = strtok(static_cast<char *>(sd_resp.data), "\n");
        while (token != NULL && count < MAX_SELECTED_PROFILES)
        {
            if (strlen(token) < MAX_PROFILE_NAME_LEN)
            {
                selected_profiles[count] = static_cast<char *>(heap_caps_calloc(strlen(token) + 1, sizeof(char), MALLOC_CAP_SPIRAM));
                strcpy(selected_profiles[count], token);
                count++;
            }
            token = strtok(NULL, "\n");
        }
    }

    return count;
}

static bool is_selected(char *profile, char **selected_profiles, int selected_profiles_count)
{
    for (int i = 0; i < selected_profiles_count; i++)
    {
        if (strcmp(profile, selected_profiles[i]) == 0)
        {
            return true;
        }
    }
    return false;
}

// Comparison function for sorting by name (alphabetical)
static int compare_by_name(const void *a, const void *b)
{
    const profile_t *prof1 = (const profile_t *)a;
    const profile_t *prof2 = (const profile_t *)b;

    return strcmp(prof1->name, prof2->name);
}

static void sort_profiles()
{
    qsort(profiles, last_profile_idx + 1, sizeof(profile_t), compare_by_name);
}

static void add_profiles_to_ui()
{
    if (lvgl_port_lock(1000))
    {
        for (int i = 0; i < last_profile_idx; i++)
        {
            profile_t *profile = profiles_get_profile(i);
            add_profile_item(i, profile);
        }
    }
    lvgl_port_unlock();
}

esp_err_t profiles_save_active_profile()
{
    profile_t *active_profile = profiles_get_active_profile();
    if (active_profile == NULL || active_profile->content == NULL)
    {
        ESP_LOGE(TAG, "No active profile to save");
        return ESP_FAIL;
    }

    char file_path[MAX_FILE_PATH_LEN + MAX_FILE_NAME_LEN] = {0};
    snprintf(file_path, MAX_FILE_PATH_LEN + MAX_FILE_NAME_LEN, "%s/%s", PROFILES_DIR, active_profile->filename);

    sd_response_t sd_resp;
    esp_err_t ret = worker_write(file_path, active_profile->content,
                                 strlen(active_profile->content), &sd_resp);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to save profile %s: %s",
                 active_profile->name,
                 sd_resp.data ? (char *)sd_resp.data : "unknown error");
    }
    else
    {
        ESP_LOGI(TAG, "Profile %s saved successfully", active_profile->name);
    }

    if (sd_resp.data != NULL)
    {
        heap_caps_free(sd_resp.data);
    }

    return ret;
}

void profiles_mark_active_profile_content_as_mutated()
{
    is_profile_content_mutated = true;
}