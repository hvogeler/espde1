#ifndef NAVI_HPP
#define NAVI_HPP

#include "esp_lvgl_port.h"
extern "C"
{
#include "profile_selection.h"
#include "brew_screen/main_pane.h"
}

class Navi
{
public:
    static constexpr size_t SCREEN_BREW = 0;
    static constexpr size_t SCREEN_PROFILE_SELECTION = 1;
    static constexpr size_t SCREEN_MAX_SCREENS = 2;

private:
    lv_obj_t *screens[SCREEN_MAX_SCREENS] = {0};
    // These need to be available to reset the BLE connection state on all screens
    // if it changes
    lv_obj_t *screen_header_labels[SCREEN_MAX_SCREENS] = {0};
    size_t current_screen = SCREEN_PROFILE_SELECTION;

public:
    static Navi &getInstance()
    {
        static Navi instance;
        return instance;
    }

    // Delete copy constructor and assignment operator
    Navi(const Navi &) = delete;
    Navi &operator=(const Navi &) = delete;

    lv_obj_t **get_screen_header_labels()
    {
        return screen_header_labels;
    }

    // Static callback functions for LVGL events
    static void next_screen_cb(lv_event_t *e)
    {
        getInstance().next_screen();
    }

    static void previous_screen_cb(lv_event_t *e)
    {
        getInstance().previous_screen();
    }

    void brew_screen()
    {
        if (lvgl_port_lock(10000))
        {
            current_screen = SCREEN_BREW;
            lv_screen_load(screens[current_screen]);
            lvgl_port_unlock();
        }
    }

    void next_screen()
    {
        if (lvgl_port_lock(100))
        {
            auto screen_idx = (++current_screen) % SCREEN_MAX_SCREENS;
            lv_screen_load(screens[screen_idx]);
            lvgl_port_unlock();
        }
    }

    void previous_screen()
    {
        if (lvgl_port_lock(100))
        {
            auto screen_idx = (--current_screen) % SCREEN_MAX_SCREENS;
            lv_screen_load(screens[screen_idx]);
            lvgl_port_unlock();
        }
    }

private:
    Navi()
    {
        navi_init();
    };
    ~Navi() = default;

    /// @brief Create all screens
    void navi_init()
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
};

#endif // NAVI_HPP
