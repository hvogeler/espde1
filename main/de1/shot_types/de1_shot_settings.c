#include "de1_shot_settings.h"
#include "../ble.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "global_constants.h"

static char *TAG = "de1_shot_settings";

extern struct gattc_profile_inst gl_profile_tab[];

void de1_shot_settings_new(de1_shot_settings_t *settings)
{
    settings->steam_settings = 0;
    settings->target_steam_temp = 160;
    settings->target_steam_length = 120;
    settings->target_hot_water_temp = 80;
    settings->target_hot_water_vol = 50;
    settings->target_hot_water_length = 60;
    settings->target_group_temp = 90;
    // settings->target_group_temp = 90 * 256;
    settings->target_espresso_vol = 200;
}

void de1_send_shot_settings(de1_shot_settings_t *settings)
{
    char *settings_log = de1_shot_settings_print(settings);
    ESP_LOGI(TAG, "Sending shot settings %s to DE1, char handle %d", settings_log, gl_profile_tab[PROFILE_A_APP_ID].shot_settings_char_handle);
    ESP_LOGI(TAG, "sizeof(de1_shot_settings_t) = %d", sizeof(de1_shot_settings_t));
    heap_caps_free(settings_log);

#if ENABLE_BLE_CONNECT
    de1_ble_write_char((uint8_t *)&settings, sizeof(de1_shot_settings_t), gl_profile_tab[PROFILE_A_APP_ID].shot_settings_char_handle);
#endif
}

char *de1_shot_settings_print(de1_shot_settings_t *settings)
{
    char *buf = heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM);
    char *template = "{\n"
                     "   steam_settings: %3d \n"
                     "   steam_temp    : %3d \n"
                     "   steam_length  : %3d \n"
                     "   hot_water_temp: %3d \n"
                     "   hot_water_vol : %3d \n"
                     "   hot_water_len : %3d \n"
                     "   group_temp    : %3d - %.1f \n"
                     "   espresso_vol  : %3d \n"
                     "}\n";
    snprintf(buf, 250, template,
             settings->steam_settings,
             settings->target_steam_temp,
             settings->target_steam_length,
             settings->target_hot_water_temp,
             settings->target_hot_water_vol,
             settings->target_hot_water_length,
             settings->target_group_temp, (double)settings->target_group_temp / 256,
             settings->target_espresso_vol);
    return buf;
}
