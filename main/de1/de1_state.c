#include "de1_state.h"
#include "ble.h"
#include "esp_gattc_api.h"
#include "esp_log.h"

static char *TAG = "de1_state";

extern struct gattc_profile_inst gl_profile_tab[];

void de1_set_state(uint8_t state)
{
    ESP_LOGI(TAG, "Sending %04X to DE1", state);
    de1_ble_write_char(&state, 1, gl_profile_tab[PROFILE_A_APP_ID].state_char_handle);
}