#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C"
{
#endif

    void sp_make_state_pane(lv_obj_t *parent);
    void sp_set_group_value(double v);
    void sp_set_mix_value(double v);
    void sp_set_flow_value(double v);
    void sp_set_pressure_value(double v);
    void sp_set_weight_value(double v);
    void sp_set_timer_value(double v);

#ifdef __cplusplus
}
#endif
