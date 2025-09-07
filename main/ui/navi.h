#pragma once
#include "lvgl.h"

enum Screen
{
    BREW = 0,
    PROFILE_SELECTION = 1,
    MAX_SCREENS = 2
};

void navi_init();
void navi_next_screen();
void navi_previous_screen();
lv_obj_t **navi_get_screen_header_labels();
int navi_get_screen_count();
void navi_brew_screen();
