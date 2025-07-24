#include "lvgl.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "profile_selection.h"
#include "brew_screen/main_pane.h"

static const char *TAG = "navi";

enum Screen
{
    BREW = 0,
    PROFILE_SELECTION = 1,
    MAX_SCREENS = 2
};

static lv_obj_t *screens[MAX_SCREENS] = {0};
static enum Screen current_screen = PROFILE_SELECTION;

void navi_init()
{
    if (lvgl_port_lock(10000))
    {
        screens[BREW] = lv_obj_create(NULL);
        make_brew_screen(screens[BREW]);

        screens[PROFILE_SELECTION] = lv_obj_create(NULL);
        make_profile_selection_screen(screens[PROFILE_SELECTION]);
        lvgl_port_unlock();
    }
    if (lvgl_port_lock(10000))
    {
        lv_screen_load(screens[current_screen]);
        lvgl_port_unlock();
    }
}

void navi_next_screen()
{
    if (lvgl_port_lock(100))
    {
        enum Screen screen_idx = (++current_screen) % MAX_SCREENS;
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}

void navi_previous_screen()
{
    if (lvgl_port_lock(100))
    {
        u_int16_t screen_idx = (--current_screen) % MAX_SCREENS;
        lv_screen_load(screens[screen_idx]);
        lvgl_port_unlock();
    }
}