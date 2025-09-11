#include "scale.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

static ds_scale_t ds_scale = {
    .weight = 0,
    .is_ble_connected = false,
};

static char *TAG = "ds_scale";
static SemaphoreHandle_t ds_scale_mutex = NULL;

void ds_set_is_ble_connected(bool v)
{
    ds_scale.is_ble_connected = v;
}

bool ds_get_is_ble_connected()
{
    return ds_scale.is_ble_connected;
}

bool ds_scale_lock(int timeout_ms, char *loc)
{
    if (ds_scale_mutex == NULL)
    {
        ds_scale_mutex = xSemaphoreCreateMutex();
    }
    if (xSemaphoreTake(ds_scale_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(TAG, "lock refused at source_id: %s", loc);
        return false;
    }
}

void ds_scale_unlock()
{
    if (!ds_scale_mutex)
    {
        ESP_LOGE(TAG, "Unlocking of uninitialized mutex failed. Call ds_scale_lock() first");
        return;
    }
    xSemaphoreGive(ds_scale_mutex);
}

void ds_set_weight(double v)
{
    ds_scale.weight = v;
}

double ds_get_weight()
{
    return ds_scale.weight;
}