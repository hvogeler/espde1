#include <string.h>
#include "profile.h"
#include "../ui/profile_selection.h"
#include "../sdcard/worker.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "cJSON.h"

static char *TAG = "profile";
static profile_t *profiles = NULL;
static int last_profile_idx = -1;
static SemaphoreHandle_t profile_mutex = NULL;
static char *SELECTED_PROFILES_FILE = MOUNT_POINT "/selprof.dat";
// static char *SELECTED_PROFILES_FILE = "/selprof.dat";

extern QueueHandle_t sd_cmdq;
extern QueueHandle_t sd_respq;
static SemaphoreHandle_t sd_worker_sem = NULL;

esp_err_t profiles_init()
{
    if (profiles != NULL)
    {
        profiles_destroy();
    }
    profiles = heap_caps_calloc(MAX_PROFILES, sizeof(profile_t), MALLOC_CAP_SPIRAM);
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

// Comparison function for sorting by name (alphabetical)
static int compare_by_name(const void *a, const void *b)
{
    const profile_t *prof1 = (const profile_t *)a;
    const profile_t *prof2 = (const profile_t *)b;

    return strcmp(prof1->name, prof2->name);
}

static void sort_profiles()
{
    if (xSemaphoreTake(profile_mutex, pdMS_TO_TICKS(1000)) == pdTRUE)
    {
        qsort(profiles, last_profile_idx + 1, sizeof(profile_t), compare_by_name);
        xSemaphoreGive(profile_mutex);
    }
}

static void add_profiles_to_ui()
{
    for (int i = 0; i < last_profile_idx; i++)
    {
        add_profile_item(i);
    }
}

profile_t *profiles_get_profile(int idx)
{
    if (idx > last_profile_idx)
    {
        return NULL;
    }

    if (xSemaphoreTake(profile_mutex, pdMS_TO_TICKS(1000)) == pdTRUE)
    {
        profile_t *ret = &(profiles[idx]);
        xSemaphoreGive(profile_mutex);
        return ret;
    }
    return NULL;
}

void profiles_set_selected(int idx, bool value)
{
    if (idx > last_profile_idx)
    {
        return;
    }

    if (xSemaphoreTake(profile_mutex, pdMS_TO_TICKS(1000)) == pdTRUE)
    {
        profiles[idx].isSelected = value;
        xSemaphoreGive(profile_mutex);
    }
    profiles_write_selected_profiles_file();
}

int *profiles_get_selected(int *count)
{
    int *profile_indexes = NULL;
    int profiles_found_count = 0;
    if (xSemaphoreTake(profile_mutex, pdMS_TO_TICKS(1000)) == pdTRUE)
    {
        for (int i = 0; i < last_profile_idx; i++)
        {
            if (profiles[i].isSelected)
            {
                profiles_found_count++;
            }
        }
        if (profiles_found_count > 0)
        {
            profile_indexes = heap_caps_calloc(profiles_found_count, sizeof(int), MALLOC_CAP_SPIRAM);
            int found_idx = 0;
            for (int i = 0; i < last_profile_idx; i++)
            {
                if (profiles[i].isSelected)
                {
                    profile_indexes[found_idx++] = i;
                }
            }
        }
        xSemaphoreGive(profile_mutex);
    }
    *count = profiles_found_count;
    return profile_indexes;
}

static esp_err_t make_profile_entry(char *fn)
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
        if (xSemaphoreTake(profile_mutex, pdMS_TO_TICKS(1000)) == pdTRUE)
        {
            // ESP_LOGI(TAG, "Profile Title: %s", title);
            last_profile_idx++;
            strcpy(profiles[last_profile_idx].filename, fn);
            strcpy(profiles[last_profile_idx].name, title);
            profiles[last_profile_idx].content = heap_caps_calloc(strlen(content) + 1, sizeof(char), MALLOC_CAP_SPIRAM);
            strcpy(profiles[last_profile_idx].content, content);
            xSemaphoreGive(profile_mutex);
        }
    }
    cJSON_Delete(title_item);

    heap_caps_free(content);
    return ESP_OK;
}

void profiles_write_selected_profiles_file()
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
    char *buf = heap_caps_calloc(buf_siz + 1, sizeof(char), MALLOC_CAP_SPIRAM);
    if (!buf)
    {
        ESP_LOGE(TAG, "Can not allocate memory for selected profiles list");
        return;
    }

    char temp_name[MAX_PROFILE_NAME_LEN + 1] = {0};
    for (int i = 0; i < count; i++)
    {
        profile_t *prof = profiles_get_profile(selected_profile_idxs[i]);
        if (prof != NULL)
        {
            snprintf(temp_name, MAX_PROFILE_NAME_LEN + 1, "%s\n", prof->name);
            strcat(buf, temp_name);
        }
    }

    sd_command_t sd_cmd = {.command_id = WRITE};
    sd_worker_sem = xSemaphoreCreateBinary();
    sd_cmd.completion_sem = sd_worker_sem;
    sd_write_par_t ppp = {.data = buf, .path = SELECTED_PROFILES_FILE};
    ppp.data_len = buf_siz;
    sd_cmd.params = (void *)&ppp;

    if (sd_cmdq)
    {
        xQueueSend(sd_cmdq, &sd_cmd, pdMS_TO_TICKS(1000));
    }
    if (xSemaphoreTake(sd_worker_sem, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "sd card operation timed out");
        vSemaphoreDelete(sd_worker_sem);
        return;
    }

    sd_response_t sd_resp;
    if (xQueueReceive(sd_respq, &sd_resp, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGW(TAG, "Response from file op timed out");
        vSemaphoreDelete(sd_worker_sem);
        return;
    }
    if (sd_resp.response_type == ERRORMESSAGE)
    {
        ESP_LOGE(TAG, "Writing selected profiles failed: %s", sd_resp.data == NULL ? "Unknown reason" : (char *)sd_resp.data);
        vSemaphoreDelete(sd_worker_sem);
        return;
    }

    ESP_LOGI(TAG, "profiles_set_selected - Write reponse: %s", (char *)sd_resp.data);
    vSemaphoreDelete(sd_worker_sem);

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

void read_selected_profiles_file()
{
    char *content = read_file_to_string(SELECTED_PROFILES_FILE);
    if (content == NULL)
    {
        write_file(SELECTED_PROFILES_FILE, "");
    }
}

esp_err_t profiles_load()
{
    // int profile_names_count = 0;
    // char **profile_names = list_directory2(PROFILES_DIR, ".json", &profile_names_count);
    // if (!profile_names) {
    //     return ESP_FAIL;
    // }

    sd_command_t sd_cmd = {.command_id = LISTDIR};
    sd_worker_sem = xSemaphoreCreateBinary();
    sd_cmd.completion_sem = sd_worker_sem;
    sd_list_dir_par_t ppp = {.path = PROFILES_DIR, .extension = ".json"};
    sd_cmd.params = (void *)&ppp;
    if (!sd_cmdq)
    {
        ESP_LOGE(TAG, "sd command queue not initialized");
        return ESP_FAIL;
    }
    xQueueSend(sd_cmdq, &sd_cmd, pdMS_TO_TICKS(1000));
    if (xSemaphoreTake(sd_worker_sem, pdMS_TO_TICKS(10000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "sd card operation timed out");
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }
    sd_response_t sd_resp;
    if (xQueueReceive(sd_respq, &sd_resp, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGW(TAG, "Response from file op timed out");
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Received sd respnse type %d", sd_resp.response_type);
    vSemaphoreDelete(sd_worker_sem);
    char **profile_names = (char **)sd_resp.data;
    for (int i = 0; i < sd_resp.data_len; i++)
    {
        make_profile_entry(profile_names[i]);
        heap_caps_free(profile_names[i]);
    }
    heap_caps_free(profile_names);
    sort_profiles();
    add_profiles_to_ui();
    return ESP_OK;
}