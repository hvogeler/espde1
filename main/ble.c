#include "ble.h"

struct gattc_profile_inst gl_profile_tab[PROFILE_NUM];
static SemaphoreHandle_t ble_mutex = NULL;

bool ble_lock(int timeout_ms, char *loc)
{
    if (ble_mutex == NULL)
    {
        ble_mutex = xSemaphoreCreateMutex();
    }

    if (xSemaphoreTake(ble_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(BLE_TAG, "BLE lock refused at source_id: %s", loc);
        return false;
    }
    return false;
}

void ble_unlock()
{
    if (!ble_mutex)
    {
        ESP_LOGE(BLE_TAG, "Unlocking of uninitialized mutex failed. Call ble_lock() first");
        return;
    }
    xSemaphoreGive(ble_mutex);
}

de1_charac_t *ble_find_charac_by_uuid(de1_charac_t *characs, int characs_len, uint16_t uuid)
{
    for (size_t i = 0; i < characs_len; i++)
    {
        if (characs[i].uuid == uuid)
        {
            return &characs[i];
        }
    }
    return NULL; // Not found
}

de1_charac_t *ble_find_charac_by_handle(de1_charac_t *characs, int characs_len, uint16_t handle)
{
    for (size_t i = 0; i < characs_len; i++)
    {
        if (characs[i].handle == handle)
        {
            return &characs[i];
        }
    }
    return NULL; // Not found
}

esp_err_t get_charac_handle(de1_charac_t *characs, int characs_len, uint16_t uuid, uint16_t *handle)
{
    de1_charac_t *charac = ble_find_charac_by_uuid(characs, characs_len, uuid);
    if (!charac)
    {
        return ESP_FAIL;
    }
    *handle = charac->handle;
    return ESP_OK;
}
