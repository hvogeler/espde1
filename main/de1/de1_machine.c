
#include "de1_machine.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

de1_machine_t de1_machine = {
    .state = DE1_STATE_SLEEP,
    .substate = DE1_SUBSTATE_READY,
    .flush_seconds = 3,
    .hot_water_temp = 61,
    .steam_temp = 112,
};

static char *TAG = "de1_machine";

static SemaphoreHandle_t de1_machine_mutex = NULL;
void de1_init()
{
    if (de1_machine_mutex == NULL)
    {
        de1_machine_mutex = xSemaphoreCreateMutex();
    }
}

bool de1_machine_lock(int timeout_ms)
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
        ESP_LOGW(TAG, "lock refused");
        return false;
    }
}

void de1_machine_unlock()
{
    xSemaphoreGive(de1_machine_mutex);
}

de1_machine_t *de1_get_machine()
{
    return &de1_machine;
}

void de1_machine_set_state(uint8_t state)
{
    de1_machine.state = state;
}

void de1_machine_set_substate(uint8_t substate)
{
    de1_machine.substate = substate;
}

void de1_set_flush_seconds(double seconds)
{
    de1_machine.flush_seconds = seconds;
}

void de1_set_hot_water_temp(double temp)
{
    de1_machine.hot_water_temp = temp;
}

void de1_set_steam_temp(double temp)
{
    de1_machine.steam_temp = temp;
}

void de1_machine_set_head_temp(double temp)
{
    de1_machine.head_temp = temp;
}