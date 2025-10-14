#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        BTN_MINUS,
        BTN_PLUS,
    } field_btn_t;

    typedef struct
    {
        int id_minus;
        int id_plus;
        char *lbl;
        char *str_value;
        double *num_value;
        char *unit;
        void (*field_btn_cb)(lv_event_t *);
    } field_config_t;

    lv_obj_t *editable_field_create(lv_obj_t *parent, field_config_t *);
    void field_set_field_value(lv_obj_t *field, char *str_value, double *num_value, char *fmt, char *unit);

#ifdef __cplusplus
}
#endif