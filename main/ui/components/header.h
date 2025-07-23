#pragma once
#include "lvgl.h"

lv_obj_t *header_create(lv_obj_t *screen, const char *title);
void header_set_connected(bool);