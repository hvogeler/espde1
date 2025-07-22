#pragma once
#include "lvgl.h"
#include "../de1/profile.h"

typedef enum {
    FIELD_TGT_WEIGHT_MINUS,
    FIELD_TGT_WEIGHT_PLUS,
    FIELD_BREW_TEMP_MINUS,
    FIELD_BREW_TEMP_PLUS,
    FIELD_STEAM_MINUS,
    FIELD_STEAM_PLUS,
    FIELD_FLUSH_MINUS,
    FIELD_FLUSH_PLUS,
    FIELD_HOT_WATER_MINUS,
    FIELD_HOT_WATER_PLUS,
} field_id_t;

void make_brew_screen(lv_obj_t *screen);
void make_profile_buttons(const int *profile_indexes, int len);
void display_active_profile(profile_content_t *pc);
