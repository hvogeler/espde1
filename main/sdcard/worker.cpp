/*
 * Different tasks need to access the sd card. The profiles will be read by the main task
 * while task selected by the user will be written by the lvgl task.
 * Since the sd card library does not support multitasking we need to provide
 * a worker tasks that performs all sd card actions on behalf of the other tasks
 */

#include "worker.h"
#include "util.h"
#include "esp_log.h"
#include <cstring>

static const char *TAG = "sd_worker";

static TaskHandle_t worker_task_handle = NULL;
static SemaphoreHandle_t sd_worker_sem = NULL;

QueueHandle_t sd_cmdq = NULL;
QueueHandle_t sd_respq = NULL;

static void make_error_response(char *errmsg, sd_response_t *sd_resp);
static void make_ok_response(char *msg, sd_response_t *sd_resp);

esp_err_t worker_read(char *file_path, sd_response_t *sd_resp)
{
    sd_command_t sd_cmd = {.command_id = READ};
    sd_worker_sem = xSemaphoreCreateBinary();
    sd_cmd.completion_sem = sd_worker_sem;
    sd_read_par_t ppp = {.path = file_path};
    sd_cmd.params = (void *)&ppp;

    if (sd_cmdq)
    {
        xQueueSend(sd_cmdq, &sd_cmd, pdMS_TO_TICKS(1000));
    }
    if (xSemaphoreTake(sd_worker_sem, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "sd card operation timed out");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("sd card operation timed out");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }

    if (xQueueReceive(sd_respq, sd_resp, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGW(TAG, "Response from file op timed out");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("Response from file op timed out");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }
    if (sd_resp->response_type == ERRORMESSAGE)
    {
        ESP_LOGE(TAG, "Reading selected profiles failed: %s", sd_resp->data == NULL ? "Unknown reason" : (char *)sd_resp->data);
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }

    vSemaphoreDelete(sd_worker_sem);
    return ESP_OK;
}

esp_err_t worker_write(char *file_path, void *data, int data_len, sd_response_t *sd_resp)
{
    sd_command_t sd_cmd = {.command_id = WRITE};
    sd_worker_sem = xSemaphoreCreateBinary();
    sd_cmd.completion_sem = sd_worker_sem;
    sd_write_par_t ppp = {.path = file_path, .data = static_cast<char *>(data)};
    ppp.data_len = data_len;
    sd_cmd.params = (void *)&ppp;

    if (sd_cmdq)
    {
        xQueueSend(sd_cmdq, &sd_cmd, pdMS_TO_TICKS(1000));
    }
    if (xSemaphoreTake(sd_worker_sem, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "sd card operation timed out");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("sd card operation timed out");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }

    if (xQueueReceive(sd_respq, sd_resp, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGW(TAG, "Response from file op timed out");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("Response from file op timed out");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }
    if (sd_resp->response_type == ERRORMESSAGE)
    {
        ESP_LOGE(TAG, "Writing selected profiles failed: %s", sd_resp->data == NULL ? "Unknown reason" : (char *)sd_resp->data);
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }

    vSemaphoreDelete(sd_worker_sem);
    return ESP_OK;
}

esp_err_t worker_list_dir(char *dir_path, sd_response_t *sd_resp)
{
    sd_command_t sd_cmd = {.command_id = LISTDIR};
    sd_worker_sem = xSemaphoreCreateBinary();
    sd_cmd.completion_sem = sd_worker_sem;
    sd_list_dir_par_t ppp = {.path = dir_path, .extension = ".json"};
    sd_cmd.params = (void *)&ppp;
    if (!sd_cmdq)
    {
        ESP_LOGE(TAG, "sd command queue not initialized");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("sd command queue not initialized");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        return ESP_FAIL;
    }

    xQueueSend(sd_cmdq, &sd_cmd, pdMS_TO_TICKS(1000));
    if (xSemaphoreTake(sd_worker_sem, pdMS_TO_TICKS(10000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "sd card operation timed out");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("sd card operation timed out");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }

    if (xQueueReceive(sd_respq, sd_resp, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        ESP_LOGW(TAG, "Response from file op timed out");
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = const_cast<char *>("Response from file op timed out");
        sd_resp->data_len = strlen(static_cast<const char *>(sd_resp->data));
        xSemaphoreGive(sd_worker_sem);
        vSemaphoreDelete(sd_worker_sem);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Received sd response type %d", sd_resp->response_type);
    xSemaphoreGive(sd_worker_sem);
    vSemaphoreDelete(sd_worker_sem);
    return ESP_OK;
}

static void sd_list_dir_helper(void *params)
{
    // esp_err_t ret = write_file("/sdcard/dudel.txt", "Ein Werwolf\n");

    sd_list_dir_par_t *list_dir_params = (sd_list_dir_par_t *)params;
    ESP_LOGI(TAG, "list_dir - path = %s, extension = %s", list_dir_params->path, list_dir_params->extension);

    int profile_names_count = 0;
    char **profile_names = list_directory2(list_dir_params->path, list_dir_params->extension, &profile_names_count);

    sd_response_t sd_resp;

    if (profile_names == NULL)
    {
        ESP_LOGI(TAG, "No profile files found in path %s", list_dir_params->path);
        make_error_response("No profile files found in path", &sd_resp);
    }
    else
    {
        sd_resp.response_type = STRINGARRAY;
        sd_resp.data = (void *)profile_names;
        sd_resp.data_len = profile_names_count;
    }
    xQueueSend(sd_respq, &sd_resp, pdMS_TO_TICKS(1000));
}

static void sd_write_helper(void *params)
{
    sd_write_par_t *write_pars = (sd_write_par_t *)params;
    ESP_LOGI(TAG, "sd_write - Writing %s to %s", write_pars->data, write_pars->path);

    esp_err_t ret = write_file(write_pars->path, write_pars->data);

    sd_response_t sd_resp;
    if (ret == ESP_OK)
    {
        make_ok_response("OK", &sd_resp);
    }
    else
    {
        make_error_response("Could not write file", &sd_resp);
    }

    xQueueSend(sd_respq, &sd_resp, pdMS_TO_TICKS(1000));
}

static void sd_read_helper(void *params)
{
    sd_read_par_t *read_pars = (sd_read_par_t *)params;
    ESP_LOGI(TAG, "sd_read - Reading from file %s", read_pars->path);

    sd_response_t sd_resp;
    char *content = read_file_to_string(read_pars->path);
    if (content != NULL)
    {
        sd_resp.response_type = BYTEARRAY;
        sd_resp.data = (void *)content;
        sd_resp.data_len = strlen(content);
    }
    else
    {
        make_error_response("Could not read file", &sd_resp);
    }

    xQueueSend(sd_respq, &sd_resp, pdMS_TO_TICKS(1000));
}

static void sd_worker_task(void *params)
{
    sd_command_t sd_cmd;

    while (1)
    {
        ESP_LOGI(TAG, "Waiting for sd card command...");
        if (xQueueReceive(sd_cmdq, &sd_cmd, portMAX_DELAY) == pdTRUE)
        {
            ESP_LOGI(TAG, "Received sd command %d", sd_cmd.command_id);
        }

        switch (sd_cmd.command_id)
        {
        case READ:
            sd_read_helper(sd_cmd.params);
            break;
        case WRITE:
            sd_write_helper(sd_cmd.params);
            break;
        case LISTDIR:
            sd_list_dir_helper(sd_cmd.params);
            break;
        default:
            ESP_LOGE(TAG, "invalid sd worker command");
        }

        if (sd_cmd.completion_sem)
        {
            xSemaphoreGive(sd_cmd.completion_sem);
        }
    }
}

esp_err_t sd_worker_init(void)
{
    if (sd_card_init() != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize sd card");
        return ESP_FAIL;
    }

    sd_cmdq = xQueueCreate(10, sizeof(sd_command_t));
    if (sd_cmdq == NULL)
    {
        ESP_LOGE(TAG, "Failed to create sd command queue");
        return ESP_FAIL;
    }
    sd_respq = xQueueCreate(10, sizeof(sd_response_t));
    if (sd_respq == NULL)
    {
        ESP_LOGE(TAG, "Failed to create sd response queue");
        return ESP_FAIL;
    }

    BaseType_t result = xTaskCreate(
        sd_worker_task,
        "sd_worker_task",
        4 * 1024,
        NULL,
        5,
        &worker_task_handle);

    if (result != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to start sd worker task");
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "sd_worker started");
    return ESP_OK;
}

static void make_ok_response(char *msg, sd_response_t *sd_resp)
{
    if (sd_resp != NULL)
    {
        sd_resp->response_type = BYTEARRAY;
        sd_resp->data = static_cast<char *>(heap_caps_calloc(strlen(msg) + 1, sizeof(char), MALLOC_CAP_SPIRAM));
        strcpy(static_cast<char *>(sd_resp->data), msg);
        sd_resp->data_len = strlen(msg);
    }
}

static void make_error_response(char *errmsg, sd_response_t *sd_resp)
{
    if (sd_resp != NULL)
    {
        sd_resp->response_type = ERRORMESSAGE;
        sd_resp->data = static_cast<char *>(heap_caps_calloc(strlen(errmsg) + 1, sizeof(char), MALLOC_CAP_SPIRAM));
        strcpy(static_cast<char *>(sd_resp->data), errmsg);
        sd_resp->data_len = strlen(errmsg);
    }
}
