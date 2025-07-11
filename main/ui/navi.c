#include "lvgl.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "profile_selection.h"
#include "brew_screen.h"

static const char *TAG = "navi";

enum Screen
{
    PROFILE_SELECTION = 0,
    BREW = 1,
    MAX_SCREENS = 2
};

static lv_obj_t *screens[MAX_SCREENS] = {0};
static uint16_t current_screen = PROFILE_SELECTION;

void navi_init()
{
    lvgl_port_lock(100);
    screens[PROFILE_SELECTION] = lv_obj_create(NULL);
    make_profile_selection_screen(screens[PROFILE_SELECTION]);

    screens[BREW] = lv_obj_create(NULL);
    make_brew_screen(screens[BREW]);
    lvgl_port_unlock();

    lvgl_port_lock(100);
    lv_screen_load(screens[current_screen]);
    lvgl_port_unlock();
}

void create_profile_btns(enum Screen screen_idx)
{
    if (screen_idx == BREW)
    {
        int profiles_found_count;
        int *sel_profs = profiles_get_selected(&profiles_found_count);
        ESP_LOGI(TAG, "%d profiles selected", profiles_found_count);
        profiles_found_count = profiles_found_count > 5 ? 5 : profiles_found_count;
        if (profiles_found_count > 0 && sel_profs != NULL)
        {
            make_profile_buttons(sel_profs, profiles_found_count);
            heap_caps_free(sel_profs);
        }
    }
}

void navi_next_screen()
{
    if (lvgl_port_lock(100))
    {
        u_int16_t screen_idx = (++current_screen) % MAX_SCREENS;
        create_profile_btns(screen_idx);
        // if (screen_idx == BREW)
        // {
        //     int profiles_found_count;
        //     int *sel_profs = profiles_get_selected(&profiles_found_count);
        //     ESP_LOGI(TAG, "%d profiles selected", profiles_found_count);
        //     profiles_found_count = profiles_found_count > 5 ? 5 : profiles_found_count;
        //     if (profiles_found_count > 0 && sel_profs != NULL)
        //     {
        //         make_profile_buttons(sel_profs, profiles_found_count);
        //         heap_caps_free(sel_profs);
        //     }
        // }
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}

void navi_previous_screen()
{
    if (lvgl_port_lock(100))
    {
        u_int16_t screen_idx = (--current_screen) % MAX_SCREENS;
        create_profile_btns(screen_idx);
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}