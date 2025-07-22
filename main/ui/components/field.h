#pragma once
#include "lvgl.h"

lv_obj_t *field_create(lv_obj_t *parent, char *lbl, char *str_value, double *num_value, char *unit);