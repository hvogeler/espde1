#pragma once
#include "lvgl.h"

lv_obj_t *view_field_create(lv_obj_t *parent, lv_obj_t **child, char *lbl, char *value);
void view_field_set_value(lv_obj_t *field, char *str_value, double *num_value, char *unit);
