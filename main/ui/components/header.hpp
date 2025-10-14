#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

lv_obj_t *header_create(lv_obj_t *screen, const char *title);
void header_set_connected(lv_obj_t *p_lbl_title, char *p_current_title, bool is_connected);

#ifdef __cplusplus
}
#endif