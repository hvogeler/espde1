#include "shot_chart.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "../../de1/machine/de1_machine.h"
#include "../components/view_field.h"

#include "../colors.h"

static const char *TAG = "shot_chart";

// Chart configuration
#define MAX_DATA_POINTS 2000
#define UPDATE_INTERVAL_MS 1000

// Global variables
static lv_obj_t *chart = NULL, *yaxis = NULL;
static lv_chart_series_t *series_group_temp, *series_group_pressure, *series_group_flow;
// static lv_timer_t *update_timer;
static uint32_t data_count = 0;

lv_coord_t validate_primary_axis_value(lv_coord_t value);
lv_coord_t validate_secondary_axis_value(lv_coord_t value);

// Data storage for each series
// static lv_coord_t group_temp_data[MAX_DATA_POINTS];
// static lv_coord_t group_pressure_data[MAX_DATA_POINTS];
// static lv_coord_t group_flow_data[MAX_DATA_POINTS];
static lv_coord_t *group_temp_data = NULL;
static lv_coord_t *group_pressure_data = NULL;
static lv_coord_t *group_flow_data = NULL;

// Function to update chart with new data
void update_chart_data(data_record_t new_record)
{
    if (!chart)
    {
        return;
    }
    if (data_count < MAX_DATA_POINTS)
    {
        // Still have room in arrays - just add new point
        group_temp_data[data_count] = new_record.group_temp;
        group_pressure_data[data_count] = new_record.group_pressure;
        group_flow_data[data_count] = new_record.group_flow;
        data_count++;

        // Set the point count for the chart
        if (chart)
        {
            lv_chart_set_point_count(chart, data_count);
        }
    }
    else
    {
        // Arrays are full - shift data left and add new point at the end
        for (uint32_t i = 0; i < MAX_DATA_POINTS - 1; i++)
        {
            group_temp_data[i] = group_temp_data[i + 1];
            group_pressure_data[i] = group_pressure_data[i + 1];
            group_flow_data[i] = group_flow_data[i + 1];
        }

        group_temp_data[MAX_DATA_POINTS - 1] = new_record.group_temp;
        group_pressure_data[MAX_DATA_POINTS - 1] = new_record.group_pressure;
        group_flow_data[MAX_DATA_POINTS - 1] = new_record.group_flow;
    }

    // Update the series with new data
    for (uint32_t i = 0; i < (data_count < MAX_DATA_POINTS ? data_count : MAX_DATA_POINTS); i++)
    {
        lv_chart_set_value_by_id(chart, series_group_temp, i, group_temp_data[i]);
        lv_chart_set_value_by_id(chart, series_group_pressure, i, group_pressure_data[i]);
        lv_chart_set_value_by_id(chart, series_group_flow, i, group_flow_data[i]);
    }

    // Refresh the chart
    lv_chart_refresh(chart);
}

// Function to create and setup the chart
lv_obj_t *create_realtime_chart(lv_obj_t *parent)
{
    group_temp_data = static_cast<lv_coord_t *>(heap_caps_malloc(MAX_DATA_POINTS * sizeof(lv_coord_t), MALLOC_CAP_SPIRAM));
    group_pressure_data = static_cast<lv_coord_t *>(heap_caps_malloc(MAX_DATA_POINTS * sizeof(lv_coord_t), MALLOC_CAP_SPIRAM));
    group_flow_data = static_cast<lv_coord_t *>(heap_caps_malloc(MAX_DATA_POINTS * sizeof(lv_coord_t), MALLOC_CAP_SPIRAM));
    if (!group_temp_data || !group_pressure_data || !group_flow_data)
    {
        ESP_LOGE(TAG, "Can not allocate memory for chart data points - %d bytes", MAX_DATA_POINTS * sizeof(lv_coord_t) * 3);
        return NULL;
    }

    // Create the chart object
    chart = lv_chart_create(parent);
    if (!chart)
    {
        return NULL;
    }
    lv_obj_set_width(chart, LV_PCT(96));
    lv_obj_set_height(chart, LV_PCT(95));
    lv_obj_update_layout(chart);
    uint32_t parent_height = lv_obj_get_height(parent);
    uint32_t chart_heith = lv_obj_get_height(chart);
    lv_coord_t y = 0;
    if (parent_height > chart_heith)
    {
        y = (parent_height - chart_heith) / 2;
    }
    lv_obj_set_x(chart, 0);
    lv_obj_set_y(chart, y);
    lv_obj_set_style_pad_all(chart, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(chart, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_radius(chart, 0, 0);
    lv_obj_set_style_border_width(chart, 0, LV_PART_MAIN);

    lv_obj_set_style_text_color(chart, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_text_font(chart, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_line_color(chart, lv_color_hex(CLR_GRID), LV_PART_MAIN);
    lv_obj_set_style_line_width(chart, 1, LV_PART_MAIN);
    lv_obj_set_style_line_opa(chart, 150, LV_PART_MAIN);

    // Configure chart properties
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 1); // Start with 1 point, will increase dynamically

    // Configure Y-axis ranges
    lv_chart_set_range(chart, LV_CHART_AXIS_SECONDARY_Y, 0, 1200); // For series_group_temp (20-100)
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 120);    // For series_group_flow and series_group_pressure (0-10)

    // Configure chart appearance
    lv_chart_set_div_line_count(chart, 13, 10); // More divisions for better readability with dual scales
    lv_obj_set_style_width(chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_height(chart, 0, LV_PART_INDICATOR);

    // Create three data series with different colors and axes
    series_group_pressure = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_GREEN), LV_CHART_AXIS_PRIMARY_Y); // 0-10 scale
    series_group_flow = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y);      // 0-10 scale
    series_group_temp = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_SECONDARY_Y);     // 20-100 scale

    // Initialize with first data point
    // data_record_t initial_record = get_new_data_record();
    // update_chart_data(initial_record);
    return chart;
}

// Create the y-axis on the right hand side of the chart. Make sure the chart
// provides enough space to its right for the y-axis scale
lv_obj_t *create_y_axis(lv_obj_t *parent, lv_obj_t *chart)
{
    lv_obj_update_layout(parent);
    int32_t chart_width = lv_obj_get_width(chart);
    int32_t chart_height = lv_obj_get_height(chart);

    lv_coord_t chart_y = lv_obj_get_y(chart);

    yaxis = lv_scale_create(parent);
    lv_scale_set_mode(yaxis, LV_SCALE_MODE_VERTICAL_RIGHT);
    lv_scale_set_label_show(yaxis, true);
    lv_scale_set_range(yaxis, 0, 12);
    lv_scale_set_total_tick_count(yaxis, 13);
    lv_scale_set_major_tick_every(yaxis, 1);
    lv_obj_set_style_length(yaxis, 5, LV_PART_ITEMS);
    lv_obj_set_style_length(yaxis, 10, LV_PART_INDICATOR);
    lv_obj_set_style_text_font(yaxis, &lv_font_montserrat_10, LV_PART_MAIN);

    lv_obj_set_style_line_color(yaxis, lv_color_hex(CLR_GRID), LV_PART_MAIN);
    lv_obj_set_style_line_color(yaxis, lv_color_hex(CLR_GRID), LV_PART_ITEMS);
    lv_obj_set_style_line_color(yaxis, lv_color_hex(CLR_GRID), LV_PART_INDICATOR);
    lv_obj_set_style_text_color(yaxis, lv_color_hex(CLR_TEXT_DIM), LV_PART_MAIN);
    lv_obj_set_style_text_opa(yaxis, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_size(yaxis, 10, chart_height);
    lv_obj_set_pos(yaxis, chart_width, chart_y);
    return yaxis;
}

// Function to cleanup resources
void cleanup_realtime_chart(void)
{
    data_count = 0;
}

// Alternative implementation with external data input function
// void add_data_point(lv_coord_t val1, lv_coord_t val2, lv_coord_t val3)
// {
//     data_record_t record;
//     // Validate input values according to their axis ranges
//     record.group_temp = validate_secondary_axis_value(val1);   // 0-10 range
//     record.group_pressure = validate_primary_axis_value(val2); // 0-10 range
//     record.group_flow = validate_primary_axis_value(val3);     // 20-100 range

//     update_chart_data(record);
// }

// Function to configure chart Y-axis ranges dynamically
// void set_chart_y_range_primary(lv_coord_t min_val, lv_coord_t max_val)
// {
//     if (chart)
//     {
//         lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, min_val, max_val);
//     }
// }

// void set_chart_y_range_secondary(lv_coord_t min_val, lv_coord_t max_val)
// {
//     if (chart)
//     {
//         lv_chart_set_range(chart, LV_CHART_AXIS_SECONDARY_Y, min_val, max_val);
//     }
// }

// Validation functions for data ranges
lv_coord_t validate_primary_axis_value(lv_coord_t value)
{
    if (value < 0)
        return 0;
    if (value > 10)
        return 10;
    return value;
}

lv_coord_t validate_secondary_axis_value(lv_coord_t value)
{
    if (value < 20)
        return 20;
    if (value > 100)
        return 100;
    return value;
}