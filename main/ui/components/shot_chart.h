#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C"
{
#endif

    // Function to simulate getting new data (replace with your actual data source)
    typedef struct
    {
        lv_coord_t group_pressure; // degrees Celsius * 10. 88C => 880C
        lv_coord_t group_flow;
        lv_coord_t group_temp;
    } data_record_t;

    lv_obj_t *create_realtime_chart(lv_obj_t *parent);
    lv_obj_t *create_y_axis(lv_obj_t *parent, lv_obj_t *chart);
    void update_chart_data(data_record_t new_record);
    void cleanup_realtime_chart(void);

#ifdef __cplusplus
}
#endif