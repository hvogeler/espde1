#include "de1_water_level.h"
#include "lwip/def.h"

extern "C"
{
#include "../de1_ble.h"
}

#include "esp_log.h"

static char *TAG = "de1_water_level";

double wl_get_current_water_level(de1_water_level_t *self)
{
    double result = ((double)ntohs(self->current_level)) / 256.0;
    return result;
}

double wl_get_refill_water_level(de1_water_level_t *self)
{
    double result = ((double)ntohs(self->refill_level)) / 256.0;
    return result;
}

/**
 * @brief Read water level from DE1 machine via BLE
 *
 * Initiates an asynchronous BLE read of the water level characteristic.
 * The result will be delivered via BLE event callbacks. The callback is in
 * ble.c in case ESP_GATTC_READ_CHAR_EVT.
 *
 * @pre BLE connected to DE1 machine
 * @pre Service discovery completed
 * @note Asynchronous operation - result comes via callback
 * @warning No connection state validation performed
 */
esp_err_t wl_read_from_de1()
{
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_WATER_LEVEL);
    if (!charac)
    {
        ESP_LOGE(TAG, "Characteristic DE1_CHARAC_WATER_LEVEL not found, abort read");
        return ESP_FAIL;
    }
    if (ble_lock(1000, "de1_water_level-1"))
    {
        ble_de1_read_char(charac);
        ble_unlock();
    }
    return ESP_OK;
}