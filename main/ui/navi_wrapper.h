#ifndef NAVI_WRAPPER_H
#define NAVI_WRAPPER_H

#include "lvgl.h"

// ONLY used by ui_actor.c

#ifdef __cplusplus
extern "C"
{
#endif

    enum ScreenC
    {
        SCREEN_BREW_C = 0,
        SCREEN_PROFILE_SELECTION_C = 1,
        SCREEN_MAX_SCREENS_C = 2
    };

    lv_obj_t **navi_get_screen_header_labels(void);
    // void navi_previous_screen();
    // void navi_next_screen();

#ifdef __cplusplus
}
#endif

#endif // NAVI_WRAPPER_H
