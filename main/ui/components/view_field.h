#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct
    {
        char *lbl;
        char *str_value;
        double *num_value;
        char *unit;
        int32_t col;
        int32_t row;
        lv_obj_t *lbl_child;
        lv_obj_t *value_child;
        int width_in_pixel;
    } view_field_config_t;

    void view_field_create(lv_obj_t *parent, view_field_config_t *);
    void view_field_set_value(lv_obj_t *field, char *str_value, double *num_value, char *unit, char *ptempl);

#ifdef __cplusplus
}
#endif