/*
 * Different tasks need to access the sd card. The profiles will be read by the main task
 * while task selected by the user will be written by the lvgl task.
 * Since the sd card library does not support multitasking we need to provide
 * a worker tasks that performs all sd card actions on behalf of the other tasks
 */

#include "worker.h"
#include "util.h"
#include "esp_log.h"

static char *TAG = "sd_worker";

static TaskHandle_t worker_task_handle = NULL;
QueueHandle_t sd_cmdq = NULL;
QueueHandle_t sd_respq = NULL;

void list_dir(void *params)
{
    sd_list_dir_par_t *list_dir_params = (sd_list_dir_par_t *)params;
    ESP_LOGI(TAG, "list_dir - path = %s, extension = %s", list_dir_params->path, list_dir_params->extension);

    int profile_names_count = 0;
    char **profile_names = list_directory2(list_dir_params->path, list_dir_params->extension, &profile_names_count);
    sd_response_t sd_resp = {
        .response_type = STRINGARRAY,
    };
    sd_resp.data = (void *)profile_names;
    sd_resp.data_len = profile_names_count;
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
            break;
        case WRITE:
            break;
        case LISTDIR:
            list_dir(sd_cmd.params);
            xSemaphoreGive(sd_cmd.completion_sem);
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