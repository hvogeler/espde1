#include "ui_actor.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "components/header.h"
#include "lvgl.h"
#include "navi.h"
#include "ui/brew_screen/state_pane.h"
#include "ui/brew_screen/profile_pane.h"
#include "ui/brew_screen/main_pane.h"

static const char *TAG = "uia";

static TaskHandle_t uia_task_handle = NULL;
static SemaphoreHandle_t uia_actor_sem = NULL;

static QueueHandle_t uia_cmdq = NULL;

uia_cmd_t *uia_cmd_new()
{
    uia_cmd_t *cmd;
    cmd = heap_caps_malloc(sizeof(uia_cmd_t), MALLOC_CAP_SPIRAM);
    cmd->operation = UIA_WRITE;
    cmd->target = UIA_HEADER_CONNECTED;
    cmd->data = NULL;
    cmd->caller = NULL;
    return cmd;
}

bool uia_is_ready()
{
    return (uia_actor_sem != NULL) && (uia_cmdq != NULL);
}

void uia_cmd_init(uia_cmd_t *cmd, uia_op_t operation, uia_target_t target, void *data, char *caller)
{
    cmd->operation = operation;
    cmd->target = target;
    cmd->data = data;
    cmd->caller = caller;
}

static void uia_actor_task(void *params);

esp_err_t uia_init()
{
    if (uia_actor_sem)
    {
        ESP_LOGE(TAG, "uia_actor already initialized");
        return ESP_FAIL;
    }
    uia_actor_sem = xSemaphoreCreateBinary();
    uia_cmdq = xQueueCreate(10, sizeof(uia_cmd_t));
    if (uia_cmdq == NULL)
    {
        ESP_LOGE(TAG, "Failed to create uia_actor command queue");
        goto except;
    }

    BaseType_t result = xTaskCreate(
        uia_actor_task,
        "uia_actor_task",
        4 * 1024,
        NULL,
        5,
        &uia_task_handle);

    if (result != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to start uia actor task");
        goto except;
    }
    ESP_LOGI(TAG, "uia actor started");
    return ESP_OK;
except:
    vSemaphoreDelete(uia_actor_sem);
    vQueueDelete(uia_cmdq);
    return ESP_FAIL;
}

void uia_cmd_delete(uia_cmd_t *cmd)
{
    if (cmd)
    {
        if (cmd->data)
        {
            heap_caps_free(cmd->data);
        }
        heap_caps_free(cmd);
    }
}

esp_err_t uia_send(uia_cmd_t *cmd)
{
    if (!cmd)
    {
        ESP_LOGE(TAG, "uia_send - cmd is NULL");
        return ESP_FAIL;
    }
    if (uia_cmdq)
    {
        char *log = uia_cmd_print(cmd);
        // ESP_LOGI(TAG, "Sending command %s", log);
        free(log);
        if (xQueueSend(uia_cmdq, cmd, pdMS_TO_TICKS(1000)) != pdTRUE)
        {
            ESP_LOGE(TAG, "Sending uia_cmd failed");
            return ESP_FAIL;
        }
    }
    else
    {
        ESP_LOGE(TAG, "cmdq not initialized");
        return ESP_FAIL;
    }
    return ESP_OK;
}

static void update_shot_info(bool is_start_new_espresso, de1_state_t state, de1_substate_t substate, de1_shot_info_t *shot_info)
{
    if (!shot_info)
    {
        ESP_LOGE(TAG, "shot_info is NULL");
        return;
    }
    sp_set_timer_value(0);
    sp_set_group_value(si_get_head_temp(shot_info));
    sp_set_mix_value(si_get_mix_temp(shot_info));
    if (state == DE1_STATE_IDLE && substate == DE1_SUBSTATE_READY)
    {
        sp_set_timer_value(si_get_timer(shot_info) / 100);
    }

    if (state == DE1_STATE_ESPRESSO)
    {
        if (is_start_new_espresso)
        {
            cleanup_realtime_chart();
        }
        sp_set_flow_value(si_get_group_flow(shot_info));
        sp_set_pressure_value(si_get_group_pressure(shot_info));
        sp_set_weight_value(1.0);
        sp_set_timer_value(si_get_timer(shot_info) / 100);

        data_record_t d = {
            .group_temp = si_get_head_temp(shot_info) * 10,
            .group_pressure = si_get_group_pressure(shot_info) * 10,
            .group_flow = si_get_group_flow(shot_info) * 10,
        };
        update_chart_data(d);
    }
}

static void uia_actor_task(void *params)
{
    uia_cmd_t cmd;
    while (1)
    {
        ESP_LOGI(TAG, "Waiting for uia command...");
        if (xQueueReceive(uia_cmdq, &cmd, portMAX_DELAY) == pdTRUE)
        {
            ESP_LOGI(TAG, "Received uia command %s from %s for %s", uia_op_to_string(cmd.operation), cmd.caller ? cmd.caller : "unknown", uia_target_to_string(cmd.target));
            if (lvgl_port_lock(1000))
            {
                switch (cmd.target)
                {
                case UIA_HEADER_CONNECTED:
                    bool *is_ble_connected = (bool *)cmd.data;
                    ESP_LOGI(TAG, "header_set_connected(%d)", *is_ble_connected);
                    lv_obj_t **screen_header_labels = navi_get_screen_header_labels();
                    header_set_connected(screen_header_labels[BREW], "Espresso", *is_ble_connected);
                    header_set_connected(screen_header_labels[PROFILE_SELECTION], "Profile Selection", *is_ble_connected);
                    break;
                case UIA_MACHINE_STATE:
                    char *state_str = (char *)cmd.data;
                    ESP_LOGI(TAG, "pp_set_state_value(%s)", state_str);
                    pp_set_state_value(state_str);
                    break;
                case UIA_MACHINE_PARAMETERS:
                    uia_machine_parameters_t *m_params = (uia_machine_parameters_t *)cmd.data;
                    ESP_LOGI(TAG, "Tank Treshold: 0x%02X", m_params->tank_treshold);

                    break;
                case UIA_ACTIVATE_DEFAULT_PROFILE:
                    int *profile_idx = (int *)cmd.data;
                    mp_activate_active_profile(*profile_idx);
                    break;
                case UIA_SHOT_INFO:
                    uia_shot_info_t *si_params = (uia_shot_info_t *)cmd.data;
                    ESP_LOGI(TAG, "New Espresso: %d, state: %s/%s, GroupTemp: %d",
                             si_params->is_start_new_espresso,
                             de1_state_to_string(si_params->state),
                             de1_substate_to_string(si_params->substate),
                             si_params->shot_info->head_temp_1);
                    update_shot_info(si_params->is_start_new_espresso, si_params->state, si_params->substate, si_params->shot_info);
                    heap_caps_free(si_params->shot_info);
                    heap_caps_free(si_params);
                    break;
                case UIA_PROFILE_PANE:
                    break;
                }
                lvgl_port_unlock();
            }
        }
    }
    ESP_LOGW(TAG, "Ending uia_actor_task");
}

// Return the uia operation name as a string. Must not be free'd
char *uia_op_to_string(uia_op_t op)
{
    {
        char *str = "Unknown";
        switch (op)
        {
        case UIA_WRITE:
            str = "WRITE";
            break;
        }
        return str;
    }
}

// Return the uia target name as a string. Must not be free'd
char *uia_target_to_string(uia_target_t tgt)
{
    {
        char *str = "Unknown";
        switch (tgt)
        {
        case UIA_HEADER_CONNECTED:
            str = "HEADER_CONNECTED";
            break;
        case UIA_PROFILE_PANE:
            str = "PROFILE_PANE";
            break;
        case UIA_MACHINE_STATE:
            str = "MACHINE_STATE";
            break;
        case UIA_MACHINE_PARAMETERS:
            str = "MACHINE_PARAMETERS";
            break;
        case UIA_ACTIVATE_DEFAULT_PROFILE:
            str = "ACTIVATE_DEFAULT_PROFILE";
            break;
        case UIA_SHOT_INFO:
            str = "SHOT_INFO";
            break;
        }
        return str;
    }
}

char *uia_cmd_print(uia_cmd_t *cmd)
{
    char *buf = heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM);
    char *template = "{\n"
                     "   operation : %s \n"
                     "   target    : %s \n"
                     "   caller    : %s \n"
                     "}\n";
    snprintf(buf, 250, template,
             uia_op_to_string(cmd->operation),
             uia_target_to_string(cmd->target),
             cmd->caller ? cmd->caller : "unknown");
    return buf;
}