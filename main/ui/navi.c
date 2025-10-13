#include "navi.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
// #include "profile_selection.h"
// #include "brew_screen/main_pane.h"


static const char *TAG = "navi";

static lv_obj_t *screens[SCREEN_MAX_SCREENS] = {0};

// These need to be available to reset the BLE connection state on all screens
// if it changes
static lv_obj_t *screen_header_labels[SCREEN_MAX_SCREENS] = {0};
static enum Screen current_screen = SCREEN_PROFILE_SELECTION;

/// @brief Create all screens
// void navi_init()
// {
//     if (lvgl_port_lock(10000))
//     {
//         screens[SCREEN_BREW] = lv_obj_create(NULL);
//         screen_header_labels[SCREEN_BREW] = make_brew_screen(screens[SCREEN_BREW]);

//         screens[SCREEN_PROFILE_SELECTION] = lv_obj_create(NULL);
//         screen_header_labels[SCREEN_PROFILE_SELECTION] = make_profile_selection_screen(screens[SCREEN_PROFILE_SELECTION]);

//         lv_screen_load(screens[current_screen]);

//         lvgl_port_unlock();
//     }
// }

lv_obj_t **navi_get_screen_header_labels()
{
    return screen_header_labels;
}

int navi_get_screen_count()
{
    return SCREEN_MAX_SCREENS;
}

void navi_brew_screen()
{
    if (lvgl_port_lock(10000))
    {
        lv_screen_load(screens[SCREEN_BREW]);
        current_screen = SCREEN_BREW;
        lvgl_port_unlock();
    }
}

void navi_next_screen()
{
    if (lvgl_port_lock(100))
    {
        enum Screen screen_idx = (++current_screen) % SCREEN_MAX_SCREENS;
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}

void navi_previous_screen()
{
    if (lvgl_port_lock(100))
    {
        u_int16_t screen_idx = (--current_screen) % SCREEN_MAX_SCREENS;
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}