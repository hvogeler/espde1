#include "state_pane.h"
#include "esp_log.h"
#include "../../de1/profile.h"
#include "../../de1/profile_content.h"
#include "../../de1/de1_machine.h"
#include "../components/view_field.h"

#include "../colors.h"

static const char *TAG = "profile_pane";
extern lv_obj_t *pane_state = NULL;

static lv_obj_t *de1_state_value = NULL;
static lv_obj_t *de1_temp_head_value = NULL;

static int32_t column_dsc[] = {100, 80, 100, 80, 100, 80, LV_GRID_TEMPLATE_LAST}; /* 2 columns with 100- and 400-px width */
static int32_t row_dsc[] = {15, 15, 15, LV_GRID_TEMPLATE_LAST};                   /* 3 100-px tall rows */

static view_field_config_t cfg_state = {
    .lbl = "State",
    .str_value = "--",
    .num_value = NULL,
    .col = 0,
    .row = 0,
};

static view_field_config_t cfg_head_temp = {
    .lbl = "Head Temp",
    .str_value = "--",
    .num_value = NULL,
    .col = 0,
    .row = 1,
};

static view_field_config_t cfg_flow = {
    .lbl = "Flow",
    .str_value = "--",
    .num_value = NULL,
    .col = 2,
    .row = 0,
};

void sp_set_state_value(char *v)
{
    view_field_set_value(cfg_state.value_child, v, NULL, NULL);
}

void sp_set_head_temp_value(double v)
{
    view_field_set_value(cfg_head_temp.value_child, NULL, &v, " C");
}

void sp_make_state_pane(lv_obj_t *parent)
{
    pane_state = lv_obj_create(parent);
    // lv_obj_set_flex_flow(pane_state, LV_FLEX_FLOW_ROW);
    // lv_obj_set_flex_align(pane_state, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_ALIGN_CENTER);
    lv_obj_set_style_flex_grow(pane_state, 1, LV_PART_MAIN);

    lv_obj_set_grid_dsc_array(pane_state, column_dsc, row_dsc);

    lv_obj_set_height(pane_state, lv_pct(20));
    lv_obj_set_style_bg_color(pane_state, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_state, 5, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_state, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_state, 0, 0);

    view_field_create(pane_state, &cfg_state);
    view_field_set_value(cfg_state.value_child, cfg_state.str_value, cfg_state.num_value, cfg_state.unit);

    view_field_create(pane_state, &cfg_head_temp);
    view_field_set_value(cfg_head_temp.value_child, cfg_head_temp.str_value, cfg_head_temp.num_value, cfg_head_temp.unit);

    view_field_create(pane_state, &cfg_flow);
    view_field_set_value(cfg_flow.value_child, cfg_flow.str_value, cfg_flow.num_value, cfg_flow.unit);
}
