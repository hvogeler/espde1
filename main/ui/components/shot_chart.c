#include "shot_chart.h"
#include "esp_log.h"
#include "../../de1/profile.h"
#include "../../de1/profile_content.h"
#include "../../de1/de1_machine.h"
#include "../components/view_field.h"

#include "../colors.h"

static const char *TAG = "shot_chart";

// Chart configuration
#define MAX_DATA_POINTS 50
#define UPDATE_INTERVAL_MS 1000

// Global variables
static lv_obj_t *chart;
static lv_chart_series_t *series_group_temp, *series_group_pressure, *series_group_flow;
static lv_timer_t *update_timer;
static uint32_t data_count = 0;

lv_coord_t validate_primary_axis_value(lv_coord_t value);
lv_coord_t validate_secondary_axis_value(lv_coord_t value);

// Data storage for each series
static lv_coord_t group_temp_data[MAX_DATA_POINTS];
static lv_coord_t group_pressure_data[MAX_DATA_POINTS];
static lv_coord_t group_flow_data[MAX_DATA_POINTS];

// Function to update chart with new data
void update_chart_data(data_record_t new_record)
{
    if (data_count < MAX_DATA_POINTS)
    {
        // Still have room in arrays - just add new point
        group_temp_data[data_count] = new_record.group_temp;
        group_pressure_data[data_count] = new_record.group_pressure;
        group_flow_data[data_count] = new_record.group_flow;
        data_count++;

        // Set the point count for the chart
        lv_chart_set_point_count(chart, data_count);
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
void create_realtime_chart(lv_obj_t *parent)
{
    // Create the chart object
    chart = lv_chart_create(parent);
    // lv_obj_set_size(chart, CHART_WIDTH, CHART_HEIGHT);
    // lv_obj_center(chart);
    lv_obj_set_width(chart, LV_PCT(100));
    lv_obj_set_height(chart, LV_PCT(100));
    lv_obj_set_style_bg_color(chart, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_radius(chart, 0, 0);
    lv_obj_set_style_border_width(chart, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(chart, 0, LV_PART_MAIN);
    lv_obj_set_style_text_color(chart, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);

    lv_obj_set_style_line_color(chart, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_line_width(chart, 1, LV_PART_MAIN);
    lv_obj_set_style_line_opa(chart, 150, LV_PART_MAIN);

    // Configure chart properties
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 1); // Start with 1 point, will increase dynamically

    // Configure Y-axis ranges
    lv_chart_set_range(chart, LV_CHART_AXIS_SECONDARY_Y, 20, 100); // For series_group_temp (20-100)
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 10);     // For series_group_flow and series_group_pressure (0-10)

    // Configure chart appearance
    lv_chart_set_div_line_count(chart, 5, 10); // More divisions for better readability with dual scales
    // lv_obj_set_style_size(chart, LV_PCT(0), LV_PCT(0), LV_PART_INDICATOR);
    lv_obj_set_style_width(chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_height(chart, 0, LV_PART_INDICATOR);

    // Create three data series with different colors and axes
    series_group_pressure = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y); // 0-10 scale
    series_group_flow = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_GREEN), LV_CHART_AXIS_PRIMARY_Y);    // 0-10 scale
    series_group_temp = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_SECONDARY_Y);    // 20-100 scale

    // Initialize with first data point
    // data_record_t initial_record = get_new_data_record();
    // update_chart_data(initial_record);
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