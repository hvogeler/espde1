#include "de1_state.h"

extern "C"
{
#include "../de1_ble.h"
}

#include "esp_gattc_api.h"
#include "esp_log.h"
#include "global_constants.h"

static char *TAG = "de1_state";

extern struct gattc_profile_inst gl_profile_tab[];

void de1_set_state(de1_state_t state)
{
    ESP_LOGI(TAG, "Sending %04X to DE1", state);
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_STATE);
    if (charac == NULL)
    {
        ESP_LOGE(TAG, "state characteristic not found");
        return;
    }

#if ENABLE_BLE_CONNECT
    if (ble_lock(1000, "de1_state-1"))
    {
        ble_de1_write_char((uint8_t *)&state, 1, charac->handle);
        ble_unlock();
    }

#endif
}

// Return the substate name as a string. Must not be free'd
char *de1_substate_to_string(de1_substate_t substate)
{
    char *state_str = "Unknown";
    switch (substate)
    {
    case DE1_SUBSTATE_ENDING:
        state_str = "Ending";
        break;
    case DE1_SUBSTATE_FINAL_HEATING:
        state_str = "Final Heating";
        break;
    case DE1_SUBSTATE_HEATING:
        state_str = "Heating";
        break;
    case DE1_SUBSTATE_POURING:
        state_str = "Pouring";
        break;
    case DE1_SUBSTATE_PREINFUSION:
        state_str = "Preinfusion";
        break;
    case DE1_SUBSTATE_READY:
        state_str = "Ready";
        break;
    case DE1_SUBSTATE_REFILL:
        state_str = "Refill";
        break;
    case DE1_SUBSTATE_STABILISING:
        state_str = "Stabilising";
        break;
    }
    return state_str;
}

// Return the state name as a string. Must not be free'd
char *de1_state_to_string(de1_state_t state)
{
    char *state_str = "Unknown";
    switch (state)
    {
    case DE1_STATE_AIR_PURGE:
        state_str = "Air Purge";
        break;
    case DE1_STATE_BUSY:
        state_str = "Busy";
        break;
    case DE1_STATE_CLEAN:
        state_str = "Clean";
        break;
    case DE1_STATE_DESCALE:
        state_str = "Descale";
        break;
    case DE1_STATE_ESPRESSO:
        state_str = "Espresso";
        break;
    case DE1_STATE_FATAL_ERROR:
        state_str = "Fatal Error";
        break;
    case DE1_STATE_GOING_TO_SLEEP:
        state_str = "Goint to Sleep";
        break;
    case DE1_STATE_HOT_WATER:
        state_str = "Hot Water";
        break;
    case DE1_STATE_HOT_WATER_RINSE:
        state_str = "Water Rinse";
        break;
    case DE1_STATE_IDLE:
        state_str = "Idle";
        break;
    case DE1_STATE_IN_BOOT_LOADER:
        state_str = "Boot";
        break;
    case DE1_STATE_INIT:
        state_str = "Init";
        break;
    case DE1_STATE_LONG_CAL:
        state_str = "Long Cal";
        break;
    case DE1_STATE_NO_REQUEST:
        state_str = "No Request";
        break;
    case DE1_STATE_REFILL:
        state_str = "Refill";
        break;
    case DE1_STATE_SELF_TEST:
        state_str = "Selftest";
        break;
    case DE1_STATE_SHORT_CAL:
        state_str = "Short Cal";
        break;
    case DE1_STATE_SKIP_TO_NEXT:
        state_str = "Skip";
        break;
    case DE1_STATE_SLEEP:
        state_str = "Sleep";
        break;
    case DE1_STATE_STEAM:
        state_str = "Steam";
        break;
    case DE1_STATE_STEAM_RINSE:
        state_str = "Steam Rinse";
        break;
    }
    return state_str;
}