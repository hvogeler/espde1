#include "lvgl.h"
#include "esp_lvgl_port.h"
#include "profile_selection.h"
#include "brew_screen.h"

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
    // vTaskDelay(pdTICKS_TO_MS(1000));

    // lv_screen_load(screens[BREW]);
    // vTaskDelay(pdTICKS_TO_MS(1000));

    // lv_screen_load(screens[PROFILE_SELECTION]);

    // lvgl_port_unlock();
}

void navi_next_screen()
{
    if (lvgl_port_lock(100))
    {
        lv_screen_load(screens[(++current_screen) % MAX_SCREENS]);
        lvgl_port_unlock();
    }
}

void navi_previous_screen()
{
    if (lvgl_port_lock(100))
    {
        lv_screen_load(screens[(--current_screen) % MAX_SCREENS]);
        lvgl_port_unlock();
    }
}