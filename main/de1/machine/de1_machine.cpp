
#include "de1_machine.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

extern "C"
{
#include "../../sdcard/worker.h"
#include "sdcard/util.h"
#include "../../ble.h"
#include "../profile/profile.h"
#include "../../decent_scale/scale.h"
}

#include "cJSON.h"
#include "ui/ui_actor.h"
#include "global_constants.h"
#include <math.h>
#include "de1_memory_registers.h"

static de1_machine_t de1_machine = {
    .state = DE1_STATE_SLEEP,
    .substate = DE1_SUBSTATE_READY,
    .steam_flow = 0.9,
    .flush_seconds = 3,
    .hot_water_temp = 61,
    .tank_treshold = 0,
    .fan_temp_treshold = 0,
    .is_ble_connected = false,
    .ble_connected_state_changed = false,
    .is_connect_to_scale = true, // Default to enabled (matches current CONNECT_TO_SCALE = 1)
};

static char *TAG = "de1_machine";
static char *MACHINE_DATA_FILE = MOUNT_POINT "/machine.dat";

static void de1_machine_load(de1_machine_t *self);
static void de1_monitor_state_task(void *pv_params);

static SemaphoreHandle_t de1_machine_mutex = NULL;

void de1_machine_init()
{
    if (de1_machine_mutex == NULL)
    {
        de1_machine_mutex = xSemaphoreCreateMutex();
    }
    de1_machine_load(&de1_machine);
#if ENABLE_BLE_CONNECT
    xTaskCreate(
        de1_monitor_state_task,   // Task function
        "monitor_de1_state_task", // Task name
        4096,                     // Stack size
        NULL,                     // Parameters
        5,                        // Priority
        NULL                      // Task handle
    );
#endif
}

bool de1_machine_lock(int timeout_ms, char *loc)
{
    if (de1_machine_mutex == NULL)
    {
        de1_machine_init();
    }
    if (xSemaphoreTake(de1_machine_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(TAG, "lock refused at source_id: %s", loc);
        return false;
    }
}

esp_err_t get_machine_state(de1_state_t *state, de1_substate_t *substate, char *loc)
{
    if (de1_machine_lock(2000, loc))
    {
        de1_machine_t *de1 = de1_get_machine();
        *state = de1->state;
        *substate = de1->substate;
        de1_machine_unlock();
        return ESP_OK;
    }
    return ESP_FAIL;
}

esp_err_t de1_machine_get_ready()
{
    de1_state_t state = DE1_STATE_SLEEP;
    de1_substate_t substate = DE1_SUBSTATE_HEATING;

    esp_err_t ret = get_machine_state(&state, &substate, "de1_machine-1-1");
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Could not get machine state, not turning on machine");
        return ESP_FAIL;
    }
    if (state == DE1_STATE_SLEEP)
    {
        ESP_LOGI(TAG, "get_ready: Machine State is: %s. Set to IDLE", de1_state_to_string(state));
        de1_set_state(DE1_STATE_IDLE);
    }

    return ESP_OK;
}

void de1_machine_save(de1_machine_t *self)
{
    char *json = NULL;
    cJSON *pc_json = cJSON_CreateObject();
    cJSON_AddNumberToObject(pc_json, "steam_flow", self->steam_flow);
    cJSON_AddNumberToObject(pc_json, "flush_seconds", self->flush_seconds);
    cJSON_AddNumberToObject(pc_json, "tank_treshold", self->tank_treshold);
    cJSON_AddNumberToObject(pc_json, "fan_temp_treshold", self->fan_temp_treshold);
    cJSON_AddBoolToObject(pc_json, "connect_to_scale", self->is_connect_to_scale);
    json = cJSON_Print(pc_json);
    sd_response_t sd_resp;
    esp_err_t ret = worker_write(MACHINE_DATA_FILE, json, strlen(json), &sd_resp);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "error worker_write(): %s", sd_resp.data == NULL ? "unknown reason" : (char *)sd_resp.data);
    }
    cJSON_Delete(pc_json);
    free(json);
}

static void de1_machine_load(de1_machine_t *self)
{
    sd_response_t sd_resp;
    esp_err_t ret = worker_read(MACHINE_DATA_FILE, &sd_resp);
    if (ret != ESP_OK)
    {
        ESP_LOGI(TAG, "Reading machine data file failed, use default values");
        return;
    }

    cJSON *machine_json = cJSON_ParseWithLength(static_cast<const char*>(sd_resp.data), sd_resp.data_len);
    cJSON *steam_flow_cjson = cJSON_GetObjectItem(machine_json, "steam_flow");
    if (steam_flow_cjson)
    {
        double steam_flow = cJSON_GetNumberValue(steam_flow_cjson);
        self->steam_flow = steam_flow;
    }
    cJSON *flush_seconds_cjson = cJSON_GetObjectItem(machine_json, "flush_seconds");
    if (flush_seconds_cjson)
    {
        double flush_seconds = cJSON_GetNumberValue(flush_seconds_cjson);
        self->flush_seconds = flush_seconds;
    }
    cJSON *tank_treshold_cjson = cJSON_GetObjectItem(machine_json, "tank_treshold");
    if (tank_treshold_cjson)
    {
        double tank_treshold = cJSON_GetNumberValue(tank_treshold_cjson);
        self->tank_treshold = tank_treshold;
    }
    cJSON *fan_temp_treshold_cjson = cJSON_GetObjectItem(machine_json, "fan_temp_treshold");
    if (fan_temp_treshold_cjson)
    {
        double fan_temp_treshold = cJSON_GetNumberValue(fan_temp_treshold_cjson);
        self->fan_temp_treshold = fan_temp_treshold;
    }
    cJSON *connect_to_scale_cjson = cJSON_GetObjectItem(machine_json, "connect_to_scale");
    if (connect_to_scale_cjson)
    {
        bool is_connect_to_scale = cJSON_IsTrue(connect_to_scale_cjson);
        self->is_connect_to_scale = is_connect_to_scale;
    }

    cJSON_Delete(machine_json);
}

void de1_machine_unlock()
{
    if (!de1_machine_mutex)
    {
        ESP_LOGE(TAG, "Unlocking of uninitialized mutex failed. Call de1_machine_lock() first");
        return;
    }
    xSemaphoreGive(de1_machine_mutex);
}

de1_machine_t *de1_get_machine()
{
    return &de1_machine;
}

de1_state_change_t de1_machine_set_state(de1_state_t new_state)
{
    if (de1_machine.state != new_state)
    {
        de1_machine.state = new_state;
        if (new_state == DE1_STATE_ESPRESSO)
        {
            return STATE_CHG_TO_ESPRESSO;
        }
    }
    return STATE_CHG_NO_CHANGE;
}

void de1_machine_set_substate(de1_substate_t substate)
{
    de1_machine.substate = substate;
}

void de1_set_flush_seconds(double seconds)
{
    de1_machine.flush_seconds = seconds;
    de1_machine_save(&de1_machine);

    if (de1_machine.is_ble_connected)
    {
        de1_write_memory(MRS_FLUSH_TIMEOUT, round(seconds * 10));
        de1_read_memory(MRS_FLUSH_TIMEOUT);
    }
}

void de1_set_hot_water_temp(double temp)
{
    de1_machine.hot_water_temp = temp;
}

void de1_set_steam_flow(double flow)
{
    de1_machine.steam_flow = flow;
    de1_machine_save(&de1_machine);

    if (de1_machine.is_ble_connected)
    {
        uint8_t value = round(flow * 100);
        de1_write_memory(MRS_STEAM_FLOW, value);
        de1_read_memory(MRS_STEAM_FLOW);
    }
}

void de1_set_machine_params()
{
    if (de1_machine.is_ble_connected)
    {
        ESP_LOGI(TAG, "Sending machine params to DE1 initially");
        de1_write_memory(MRS_FLUSH_TIMEOUT, round(de1_machine.flush_seconds * 10));
        de1_read_memory(MRS_FLUSH_TIMEOUT);

        uint8_t value = round(de1_machine.steam_flow * 100);
        de1_write_memory(MRS_STEAM_FLOW, value);
        de1_read_memory(MRS_STEAM_FLOW);

        uint8_t value1 = round(de1_machine.fan_temp_treshold);
        de1_write_memory(MRS_FAN_TEMP_THRESHOLD, value1);
        de1_read_memory(MRS_FAN_TEMP_THRESHOLD);
    }
}

void de1_set_is_ble_connected(bool v)
{
    de1_machine.is_ble_connected = v;
}

bool de1_get_is_ble_connected()
{
    return de1_machine.is_ble_connected;
}

bool de1_get_is_connect_to_scale()
{
    return de1_machine.is_connect_to_scale;
}

void de1_machine_sleep()
{
    de1_set_state(DE1_STATE_SLEEP);
}

// AI's approach to stop espresso when target weight is reached
static void check_weight_and_stop_pouring()
{
    if (de1_machine.state != DE1_STATE_ESPRESSO || de1_machine.substate != DE1_SUBSTATE_POURING)
    {
        return;
    }

    double current_weight = 0.0;
    if (!scale_lock(100, "check_weight_stop"))
    {
        return;
    }

    if (!scale_get_is_ble_connected())
    {
        scale_unlock();
        return;
    }

    current_weight = scale_get_weight();
    scale_unlock();

    if (profiles_lock(100))
    {
        profile_content_t *active_profile = profiles_get_active_profile_content();
        if (active_profile != NULL && active_profile->target_weight > 0)
        {
            double target_weight_adjusted = active_profile->target_weight - 2.0;

            if (current_weight >= target_weight_adjusted)
            {
                ESP_LOGI(TAG, "Target weight reached: %.1fg >= %.1fg (target: %.1fg - 2g drip), stopping shot",
                         current_weight, target_weight_adjusted, active_profile->target_weight);
                de1_set_state(DE1_STATE_SKIP_TO_NEXT);
            }
        }
        profiles_unlock();
    }
}

// Heiko's approach to stop espresso when target weight is reached
// static void stop_espresso_for_weight(de1_state_t state, de1_substate_t substate)
// {
//     if (state == DE1_STATE_ESPRESSO && substate == DE1_SUBSTATE_POURING)
//     {
//         if (scale_lock(100, "de1_ble-1"))
//         {
//             double current_weight = scale_get_weight();
//             if (profiles_lock(100))
//             {
//                 profile_content_t *pc = profiles_get_active_profile_content();
//                 if (pc)
//                 {
//                     if (pc->target_weight - current_weight < 2.0)
//                     {
//                         // Target weight reached, stop espresso
//                         de1_set_state(DE1_STATE_IDLE);
//                     }
//                 }
//                 profiles_unlock();
//             }
//             scale_unlock();
//         }
//     }
// }

static void de1_monitor_state_task(void *pv_params)
{
    ESP_LOGI(TAG, "Starting BLE monitoring task");
    int count = 0;
    bool is_machine_initialized = false;
    while (1)
    {
        if (de1_machine_lock(1000, "de1_machine-1"))
        {
            if (!is_machine_initialized)
            {
                if (de1_get_is_ble_connected())
                {
                    de1_set_machine_params();
                    is_machine_initialized = true;
                }
            }
            if (count % 10 == 0)
            {
                uia_cmd_t cmd;
                uia_cmd_init(&cmd, UIA_WRITE, UIA_HEADER_CONNECTED, &de1_machine.is_ble_connected, "de1_machine-1");
                uia_send(&cmd);
            }
            if (count++ > 10000)
            {
                count = 0;
            }

            check_weight_and_stop_pouring();

            uia_cmd_t cmd;
            if (de1_machine.state == DE1_STATE_IDLE)
            {
                uia_cmd_init(&cmd, UIA_WRITE, UIA_MACHINE_STATE, de1_substate_to_string(de1_machine.substate), "de1_machine-2");
            }
            else
            {
                uia_cmd_init(&cmd, UIA_WRITE, UIA_MACHINE_STATE, de1_state_to_string(de1_machine.state), "de1_machine-2");
            }
            uia_send(&cmd);
            de1_machine_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
