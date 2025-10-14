#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C"
{
#endif

#include "../../de1/profile/profile.h"
    lv_obj_t *make_brew_screen(lv_obj_t *screen);
    void make_profile_buttons(const int *profile_indexes, int len);
    void display_active_profile(profile_content_t *pc);
    void mp_activate_active_profile(int);

#ifdef __cplusplus
}
#endif