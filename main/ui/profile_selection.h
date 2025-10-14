#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C"
{
#endif

#include "../de1/profile/profile.h"

    lv_obj_t *make_profile_selection_screen(lv_obj_t *screen);
    void add_profile_item(const int profile_idx, const profile_t *profile);

#ifdef __cplusplus
}
#endif
