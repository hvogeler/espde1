#pragma once
#include <stdint.h>
#include "../profile_content.h"

typedef struct __attribute__((packed))
{
    uint8_t steam_settings;
    uint8_t target_steam_temp;
    uint8_t target_steam_length;
    uint8_t target_hot_water_temp;
    uint8_t target_hot_water_vol;
    uint8_t target_hot_water_length;
    uint8_t target_espresso_vol;
    uint16_t target_group_temp;
} de1_shot_settings_t;

void de1_shot_settings_new(de1_shot_settings_t *settings);
void de1_send_shot_settings(de1_shot_settings_t *settings);
char *de1_shot_settings_print(de1_shot_settings_t *settings);