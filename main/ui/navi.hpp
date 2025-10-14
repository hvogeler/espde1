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

    void brew_screen();
    void next_screen();
    void previous_screen();

private:
    Navi()
    {
        navi_init();
    };
    ~Navi() = default;

    /// @brief Create all screens
    void navi_init();
};

#endif // NAVI_HPP
