#include "navi.hpp"
#include "esp_log.h"
#include "esp_lvgl_port.h"

/// @brief Create all screens
void Navi::navi_init()
{
    if (lvgl_port_lock(10000))
    {
        screens[SCREEN_BREW] = lv_obj_create(NULL);
        screen_header_labels[SCREEN_BREW] = make_brew_screen(screens[SCREEN_BREW]);

        screens[SCREEN_PROFILE_SELECTION] = lv_obj_create(NULL);
        screen_header_labels[SCREEN_PROFILE_SELECTION] = make_profile_selection_screen(screens[SCREEN_PROFILE_SELECTION]);

        lv_screen_load(screens[current_screen]);

        lvgl_port_unlock();
    }
}

void Navi::brew_screen()
{
    if (lvgl_port_lock(10000))
    {
        current_screen = SCREEN_BREW;
        lv_screen_load(screens[current_screen]);
        lvgl_port_unlock();
    }
}

void Navi::next_screen()
{
    if (lvgl_port_lock(100))
    {
        auto screen_idx = (++current_screen) % SCREEN_MAX_SCREENS;
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}

void Navi::previous_screen()
{
    if (lvgl_port_lock(100))
    {
        auto screen_idx = (--current_screen) % SCREEN_MAX_SCREENS;
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}
