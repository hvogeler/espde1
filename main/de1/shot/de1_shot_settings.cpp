#include "de1_shot_settings.h"

extern "C"
{
#include "../de1_ble.h"
}

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "global_constants.h"
#include "lwip/def.h"
#include <math.h>

static const char *TAG = "de1_shot_settings";

extern struct gattc_profile_inst gl_profile_tab[];

void de1_shot_settings_new(de1_shot_settings_t *settings)
{
    settings->steam_settings = 0;
    settings->target_steam_temp = 160;
    settings->target_steam_length = 120;
    settings->target_hot_water_temp = 80;
    settings->target_hot_water_vol = 50;
    settings->target_hot_water_length = 60;
    // settings->target_group_temp = 90;
    shot_settings_set_target_group_temp(settings, 51);
    settings->target_espresso_vol = 200;
}

void de1_send_shot_settings(de1_shot_settings_t *settings)
{
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_SHOT_SETTINGS);
    if (charac == NULL)
    {
        ESP_LOGE(TAG, "shot_settings characteristic not found");
        return;
    }

    char *settings_log = de1_shot_settings_print(settings);
    ESP_LOGI(TAG, "Sending shot settings %s to DE1, char handle %d", settings_log, charac->handle);
    ESP_LOGI(TAG, "sizeof(de1_shot_settings_t) = %d", sizeof(de1_shot_settings_t));
    heap_caps_free(settings_log);

#if ENABLE_BLE_CONNECT
    if (ble_lock(1000, "de1_shot_settings-1"))
    {
        ble_de1_write_char((uint8_t *)settings, sizeof(de1_shot_settings_t), charac->handle);
        ble_unlock();
    }
#endif
}

void de1_read_shot_settings()
{
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_SHOT_SETTINGS);
    if (ble_lock(1000, "de1_shot_settings-1"))
    {
        ble_de1_read_char(charac);
        ble_unlock();
    }
}

char *de1_shot_settings_print(de1_shot_settings_t *settings)
{
    char *buf = static_cast<char *>(heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM));
    const char *format_template = "{\n"
                                  "   steam_settings: %3d \n"
                                  "   steam_temp    : %3d \n"
                                  "   steam_length  : %3d \n"
                                  "   hot_water_temp: %3d \n"
                                  "   hot_water_vol : %3d \n"
                                  "   hot_water_len : %3d \n"
                                  "   group_temp    : %3d - %.1f \n"
                                  "   espresso_vol  : %3d \n"
                                  "}\n";
    snprintf(buf, 250, format_template,
             settings->steam_settings,
             settings->target_steam_temp,
             settings->target_steam_length,
             settings->target_hot_water_temp,
             settings->target_hot_water_vol,
             settings->target_hot_water_length,
             settings->target_group_temp, shot_settings_get_target_group_temp(settings),
             settings->target_espresso_vol);
    return buf;
}

// =============================================================================
// GETTER FUNCTIONS
// =============================================================================

uint8_t shot_settings_get_steam_settings(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->steam_settings;
}

uint8_t shot_settings_get_target_steam_temp(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->target_steam_temp;
}

uint8_t shot_settings_get_target_steam_length(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->target_steam_length;
}

uint8_t shot_settings_get_target_hot_water_temp(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->target_hot_water_temp;
}

uint8_t shot_settings_get_target_hot_water_vol(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->target_hot_water_vol;
}

uint8_t shot_settings_get_target_hot_water_length(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->target_hot_water_length;
}

uint8_t shot_settings_get_target_espresso_vol(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return settings->target_espresso_vol;
}

double shot_settings_get_target_group_temp(const de1_shot_settings_t *settings)
{
    if (settings == NULL)
        return 0;
    return (double)ntohs(settings->target_group_temp) / 256;
}

// =============================================================================
// SETTER FUNCTIONS
// =============================================================================

void shot_settings_set_steam_settings(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->steam_settings = value;
}

void shot_settings_set_target_steam_temp(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->target_steam_temp = value;
}

void shot_settings_set_target_steam_length(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->target_steam_length = value;
}

void shot_settings_set_target_hot_water_temp(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->target_hot_water_temp = value;
}

void shot_settings_set_target_hot_water_vol(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->target_hot_water_vol = value;
}

void shot_settings_set_target_hot_water_length(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->target_hot_water_length = value;
}

void shot_settings_set_target_espresso_vol(de1_shot_settings_t *settings, uint8_t value)
{
    if (settings == NULL)
        return;
    settings->target_espresso_vol = value;
}

void shot_settings_set_target_group_temp(de1_shot_settings_t *settings, double value)
{
    if (settings == NULL)
        return;
    uint16_t temp = round(value * 256);
    settings->target_group_temp = htons(temp);
}