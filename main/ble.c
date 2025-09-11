#include "ble.h"
#include "esp_log.h"

static char *TAG = "ble";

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

// esp_err_t get_charac_handle(de1_charac_t *characs, int characs_len, uint16_t uuid, uint16_t *handle)
// {
//     de1_charac_t *charac = ble_find_charac_by_uuid(characs, characs_len, uuid);
//     if (!charac)
//     {
//         return ESP_FAIL;
//     }
//     *handle = charac->handle;
//     return ESP_OK;
// }

esp_err_t get_char_handle(esp_gattc_char_elem_t *characs, int len, uint16_t charac_uuid16, uint16_t *charac_handle)
{
    for (int i = 0; i < len; i++)
    {
        if (characs[i].uuid.uuid.uuid16 == charac_uuid16)
        {
            *charac_handle = characs[i].char_handle;
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

void uuid128_to_string(const uint8_t *uuid128, char *str_buf, size_t buf_size)
{
    // UUID128 format: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
    // ESP-IDF stores UUID128 in little-endian format
    snprintf(str_buf, buf_size,
             "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             uuid128[15], uuid128[14], uuid128[13], uuid128[12],                      // bytes 15-12
             uuid128[11], uuid128[10],                                                // bytes 11-10
             uuid128[9], uuid128[8],                                                  // bytes 9-8
             uuid128[7], uuid128[6],                                                  // bytes 7-6
             uuid128[5], uuid128[4], uuid128[3], uuid128[2], uuid128[1], uuid128[0]); // bytes 5-0
}
