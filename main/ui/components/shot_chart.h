#pragma once
#include "lvgl.h"

// Function to simulate getting new data (replace with your actual data source)
typedef struct
{
    lv_coord_t value1;
    lv_coord_t value2;
    lv_coord_t value3;
} data_record_t;

void create_realtime_chart(lv_obj_t *parent);
void update_chart_data(data_record_t new_record);
void cleanup_realtime_chart(void);