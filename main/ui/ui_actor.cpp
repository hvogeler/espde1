#include "ui_actor.h"

#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "components/header.hpp"
#include "lvgl.h"
#include "navi.hpp"

extern "C"
{
#include "ui/brew_screen/state_pane.h"
#include "ui/brew_screen/profile_pane.h"
#include "ui/brew_screen/main_pane.h"
}
#include "esp_timer.h"

#define LOG_UIA 0

static const char *TAG = "uia";

static TaskHandle_t uia_task_handle = NULL;
static SemaphoreHandle_t uia_actor_sem = NULL;

static QueueHandle_t uia_cmdq = NULL;

uia_cmd_t *uia_cmd_new()
{
    uia_cmd_t *cmd;
    cmd = static_cast<uia_cmd_t *>(heap_caps_malloc(sizeof(uia_cmd_t), MALLOC_CAP_SPIRAM));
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

/**
 * @brief Initialize a UIA command structure
 *
 * This function initializes all fields of a UIA (User Interface Action) command
 * structure with the provided parameters. The command structure is used to
 * encapsulate operation requests with their associated data and metadata.
 *
 * @param[out] cmd       Pointer to the UIA command structure to initialize.
 *                       Must not be NULL.
 * @param[in]  operation The operation type to be performed
 * @param[in]  target    The target object/component for the operation
 * @param[in]  data      Pointer to operation-specific data. Can be NULL if
 *                       no additional data is required for the operation.
 * @param[in]  caller    String identifier of the calling function/module.
 *                       Used for debugging and logging purposes. Can be NULL.
 *
 * @pre cmd must point to a valid uia_cmd_t structure
 * @pre The cmd parameter must not be NULL
 *
 * @post All fields of the cmd structure are initialized with provided values
 * @post The command is ready to be processed by the UIA system
 *
 * @note This function performs a shallow copy of pointers. The caller is
 *       responsible for ensuring that the data and caller pointers remain
 *       valid for the lifetime of the command structure.
 *
 * @warning No validation is performed on the input parameters. Ensure that
 *          the cmd pointer is valid before calling this function.
 *
 * @see uia_cmd_execute()
 * @see uia_cmd_cleanup()
 *
 * @since Version 1.0
 */
void uia_cmd_init(uia_cmd_t *cmd, uia_op_t operation, uia_target_t target, void *data, char *caller)
{
    cmd->operation = operation;
    cmd->target = target;
    cmd->data = data;
    cmd->caller = caller;
}

static void uia_actor_task(void *params);

/**
 * @brief Initialize the UIA (User Interface Action) actor system
 *
 * This function sets up the complete UIA actor system by creating the necessary
 * synchronization primitives and starting the actor task. The system uses a
 * command queue pattern to handle UI operations asynchronously.
 *
 * The initialization process includes:
 * - Creating a binary semaphore for synchronization
 * - Creating a command queue with capacity for 10 commands
 * - Starting the UIA actor task with 4KB stack size and priority 5
 *
 * @return esp_err_t Result of the initialization
 * @retval ESP_OK        Initialization successful, UIA system is ready
 * @retval ESP_FAIL      Initialization failed due to:
 *                       - System already initialized
 *                       - Queue creation failure
 *                       - Task creation failure
 *
 * @pre FreeRTOS must be running
 * @pre Sufficient heap memory must be available for queue and task creation
 *
 * @post On success: UIA actor task is running and ready to process commands
 * @post On failure: All partially created resources are cleaned up
 *
 * @note This function must be called only once during system initialization.
 *       Subsequent calls will return ESP_FAIL.
 *
 * @note The actor task runs with priority 5 and 4KB stack size. Adjust
 *       these values if needed for your system requirements.
 *
 * @warning This function is not thread-safe. Call only from main thread
 *          during system startup.
 *
 * @see uia_deinit()
 * @see uia_cmd_init()
 * @see uia_actor_task()
 *
 * @example
 * @code
 * // Initialize UIA system during app startup
 * esp_err_t ret = uia_init();
 * if (ret != ESP_OK) {
 *     ESP_LOGE(TAG, "Failed to initialize UIA system");
 *     return ret;
 * }
 * ESP_LOGI(TAG, "UIA system ready");
 * @endcode
 *
 * @since Version 1.0
 */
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
        vSemaphoreDelete(uia_actor_sem);
        return ESP_FAIL;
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
        goto except1;
    }
    ESP_LOGI(TAG, "uia actor started");
    return ESP_OK;
except1:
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

/// @brief Send a command to the ui actor
/// @param cmd
/// @return ESP_FAIL if command could not be sent on queue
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
        if (xQueueSend(uia_cmdq, cmd, pdMS_TO_TICKS(3000)) != pdTRUE)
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
    static uint64_t timer_start = 0;
    static uint64_t a_million = 1000 * 1000;

    if (!shot_info)
    {
        ESP_LOGE(TAG, "shot_info is NULL");
        return;
    }
    sp_set_group_value(si_get_head_temp(shot_info));
    sp_set_mix_value(si_get_mix_temp(shot_info));

    if (state == DE1_STATE_HOT_WATER_RINSE || state == DE1_STATE_STEAM || state == DE1_STATE_HOT_WATER)
    {
        if (is_start_new_espresso)
        {
            timer_start = esp_timer_get_time();
            ESP_LOGI(TAG, "Reset timer for state %s", de1_state_to_string(state));
        }
        sp_set_timer_value((esp_timer_get_time() - timer_start) / a_million);
        return;
    }

    if (state == DE1_STATE_ESPRESSO && (substate == DE1_SUBSTATE_POURING || substate == DE1_SUBSTATE_PREINFUSION))
    {
        if (is_start_new_espresso)
        {
            cleanup_realtime_chart();
            timer_start = esp_timer_get_time();
            ESP_LOGI(TAG, "Reset timer for state %s", de1_state_to_string(state));
        }
        sp_set_flow_value(si_get_group_flow(shot_info));
        sp_set_pressure_value(si_get_group_pressure(shot_info));
        // sp_set_weight_value(1.0);
        sp_set_timer_value((esp_timer_get_time() - timer_start) / a_million);

        // multiply by 10 to get 1 digit precision in chart
        data_record_t d = {
            .group_pressure = static_cast<lv_coord_t>(si_get_group_pressure(shot_info) * 10),
            .group_flow = static_cast<lv_coord_t>(si_get_group_flow(shot_info) * 10),
            .group_temp = static_cast<lv_coord_t>(si_get_head_temp(shot_info) * 10),
        };
        ESP_LOGI(TAG, "---------> group_temp = %d", d.group_temp);
        update_chart_data(d);
    }
}

static void uia_actor_task(void *params)
{
    uia_cmd_t cmd;
    char profile_selection_title_with_version[65] = {0};
    while (1)
    {
#if LOG_UIA
        ESP_LOGI(TAG, "Waiting for uia command...");
#endif
        if (xQueueReceive(uia_cmdq, &cmd, portMAX_DELAY) == pdTRUE)
        {
#if LOG_UIA
            ESP_LOGI(TAG, "Received uia command %s from %s for %s", uia_op_to_string(cmd.operation), cmd.caller ? cmd.caller : "unknown", uia_target_to_string(cmd.target));
#endif
            if (lvgl_port_lock(1000))
            {
                switch (cmd.target)
                {
                case UIA_HEADER_CONNECTED:
                {
                    bool *is_ble_connected = (bool *)cmd.data;
#if LOG_UIA
                    ESP_LOGI(TAG, "header_set_connected(%d)", *is_ble_connected);
#endif
                    snprintf(profile_selection_title_with_version, 64, "%s - v%s", "Profile Selection", CONFIG_APP_PROJECT_VER);
                    lv_obj_t **screen_header_labels = Navi::getInstance().get_screen_header_labels();
                    header_set_connected(screen_header_labels[Navi::SCREEN_BREW], "Espresso", *is_ble_connected);
                    header_set_connected(screen_header_labels[Navi::SCREEN_PROFILE_SELECTION], profile_selection_title_with_version, *is_ble_connected);
                    break;
                }
                case UIA_MACHINE_STATE:
                {
                    char *state_str = (char *)cmd.data;
#if LOG_UIA
                    ESP_LOGI(TAG, "pp_set_state_value(%s)", state_str);
#endif
                    pp_set_state_value(state_str);
                    break;
                }
                case UIA_MACHINE_PARAMETERS:
                {
                    uia_machine_parameters_t *m_params = (uia_machine_parameters_t *)cmd.data;
                    ESP_LOGI(TAG, "Tank Treshold: 0x%02X", m_params->tank_treshold);

                    break;
                }
                case UIA_ACTIVATE_DEFAULT_PROFILE:
                {
                    int *profile_idx = (int *)cmd.data;
                    mp_activate_active_profile(*profile_idx);
                    break;
                }
                case UIA_SHOT_INFO:
                {
                    uia_shot_info_t *si_params = (uia_shot_info_t *)cmd.data;
#if LOG_UIA
                    ESP_LOGI(TAG, "New Espresso: %d, state: %s/%s, GroupTemp: %d",
                             si_params->is_start_new_espresso,
                             de1_state_to_string(si_params->state),
                             de1_substate_to_string(si_params->substate),
                             si_params->shot_info->head_temp_1);
#endif
                    update_shot_info(si_params->is_start_new_espresso, si_params->state, si_params->substate, si_params->shot_info);
                    heap_caps_free(si_params->shot_info);
                    heap_caps_free(si_params);
                    break;
                }
                case UIA_SCALE_WEIGHT:
                {
                    sp_set_weight_value(*(double *)cmd.data);
                    break;
                }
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
        case UIA_SCALE_WEIGHT:
            str = "SCALE_WEIGHT";
            break;
        }
        return str;
    }
}

char *uia_cmd_print(uia_cmd_t *cmd)
{
    char *buf = static_cast<char *>(heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM));
    const char *format_template = "{\n"
                                  "   operation : %s \n"
                                  "   target    : %s \n"
                                  "   caller    : %s \n"
                                  "}\n";
    snprintf(buf, 250, format_template,
             uia_op_to_string(cmd->operation),
             uia_target_to_string(cmd->target),
             cmd->caller ? cmd->caller : "unknown");
    return buf;
}