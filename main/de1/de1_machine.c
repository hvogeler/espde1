
#include "de1_machine.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "../sdcard/worker.h"
#include "sdcard/util.h"
#include "cJSON.h"
#include "esp_lvgl_port.h"
#include "ui/brew_screen/state_pane.h"

de1_machine_t de1_machine = {
    .state = DE1_STATE_SLEEP,
    .substate = DE1_SUBSTATE_READY,
    .flush_seconds = 3,
    .hot_water_temp = 61,
    .steam_flow = 0.9,
};

static char *TAG = "de1_machine";
static char *MACHINE_DATA_FILE = MOUNT_POINT "/machine.dat";

static void de1_machine_load(de1_machine_t *self);
bool de1_machine_lock(int timeout_ms, char *);
void de1_machine_unlock();

static SemaphoreHandle_t de1_machine_mutex = NULL;

void de1_init()
{
    if (de1_machine_mutex == NULL)
    {
        de1_machine_mutex = xSemaphoreCreateMutex();
    }
    de1_machine_load(&de1_machine);
}

static void get_machine_state(de1_state_t *state, de1_substate_t *substate, char *loc)
{
    if (de1_machine_lock(1000, loc))
    {
        de1_machine_t *de1 = de1_get_machine();
        *state = de1->state;
        *substate = de1->substate;
        de1_machine_unlock();
    }
}

esp_err_t de1_machine_get_ready()
{
    de1_state_t state = DE1_STATE_SLEEP;
    de1_substate_t substate = DE1_SUBSTATE_HEATING;

    get_machine_state(&state, &substate, "de1_machine-1-1");
    if (state != DE1_STATE_IDLE)
    {
        ESP_LOGI(TAG, "get_ready: Machine State is: %s. Set to IDLE", de1_state_to_string(state));
        de1_set_state(DE1_STATE_IDLE);
        bool is_idle = false;
        int timeout_count = 0;
        while (!is_idle && timeout_count < 30)
        {
            get_machine_state(&state, &substate, "de1_machine-1-2");
            if (state == DE1_STATE_IDLE)
            {
                is_idle = true;
                continue;
            }
            timeout_count++;
            vTaskDelay(pdMS_TO_TICKS(2000));
        }
        if (timeout_count >= 30)
        {
            ESP_LOGW(TAG, "Timeout waiting for idle state change");
        }
    }

    get_machine_state(&state, &substate, "de1_machine-1-3");
    if (state == DE1_STATE_IDLE)
    {
        ESP_LOGI(TAG, "get_ready: Machine State is: %s/%s. Wait for READY sub_state", de1_state_to_string(state), de1_substate_to_string(substate));
        if (lvgl_port_lock(1000))
        {
            sp_set_state_value(de1_substate_to_string(substate));
            lvgl_port_unlock();
        }

        ESP_LOGI(TAG, "Wait 180s for machine to become ready");
        int wait_secs = 0;
        get_machine_state(&state, &substate, "de1_machine-1-4");
        while (substate != DE1_SUBSTATE_READY)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
            wait_secs++;
            if (wait_secs > 180)
            {
                ESP_LOGE(TAG, "Waiting for machine to get ready timed out");
                de1_machine_unlock();
                return ESP_FAIL;
            }
            if (wait_secs % 30 == 0)
            {
                ESP_LOGI(TAG, "   %ds: still waiting...", wait_secs);
            }
            get_machine_state(&state, &substate, "de1_machine-1-5");
        }
    }
    else
    {
        ESP_LOGE(TAG, "Invalid Machine State: %s. Expected IDLE", de1_state_to_string(state));
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "   Machine Ready");
    return ESP_OK;
}

bool de1_machine_lock(int timeout_ms, char *loc)
{
    if (de1_machine_mutex == NULL)
    {
        de1_init();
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

void de1_machine_save(de1_machine_t *self)
{
    char *json = NULL;
    cJSON *pc_json = cJSON_CreateObject();
    cJSON_AddNumberToObject(pc_json, "steam_flow", self->steam_flow);
    cJSON_AddNumberToObject(pc_json, "flush_seconds", self->flush_seconds);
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

void de1_machine_load(de1_machine_t *self)
{
    sd_response_t sd_resp;
    esp_err_t ret = worker_read(MACHINE_DATA_FILE, &sd_resp);
    if (ret != ESP_OK)
    {
        ESP_LOGI(TAG, "Reading machine data file failed, use default values");
        return;
    }

    cJSON *machine_json = cJSON_ParseWithLength(sd_resp.data, sd_resp.data_len);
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

    cJSON_Delete(machine_json);
}

void de1_machine_unlock()
{
    xSemaphoreGive(de1_machine_mutex);
}

de1_machine_t *de1_get_machine()
{
    return &de1_machine;
}

void de1_machine_set_state(de1_state_t state)
{
    de1_machine.state = state;
}

void de1_machine_set_substate(de1_substate_t substate)
{
    de1_machine.substate = substate;
}

void de1_set_flush_seconds(double seconds)
{
    de1_machine.flush_seconds = seconds;
    de1_machine_save(&de1_machine);
}

void de1_set_hot_water_temp(double temp)
{
    de1_machine.hot_water_temp = temp;
}

void de1_set_steam_flow(double flow)
{
    de1_machine.steam_flow = flow;
    de1_machine_save(&de1_machine);
}

// void de1_machine_set_head_temp(double temp)
// {
//     de1_machine.head_temp = temp;
// }