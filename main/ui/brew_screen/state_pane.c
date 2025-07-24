#include "state_pane.h"
#include "esp_log.h"
#include "../../de1/profile.h"
#include "../../de1/profile_content.h"
#include "../../de1/de1_machine.h"
#include "../components/view_field.h"

#include "../colors.h"

static const char *TAG = "profile_pane";
extern lv_obj_t *pane_state = NULL;

lv_obj_t *de1_state_value = NULL;
lv_obj_t *de1_temp_head_value = NULL;

static int32_t column_dsc[] = {100, 80, 100, 80, 100, 80, LV_GRID_TEMPLATE_LAST}; /* 2 columns with 100- and 400-px width */
static int32_t row_dsc[] = {15, 15, 15, LV_GRID_TEMPLATE_LAST};       /* 3 100-px tall rows */

void make_state_pane(lv_obj_t *parent)
{
    pane_state = lv_obj_create(parent);
    // lv_obj_set_flex_flow(pane_state, LV_FLEX_FLOW_ROW);
    // lv_obj_set_flex_align(pane_state, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_ALIGN_CENTER);
    lv_obj_set_style_flex_grow(pane_state, 1, LV_PART_MAIN);

    lv_obj_set_grid_dsc_array(pane_state, column_dsc, row_dsc);

    lv_obj_set_height(pane_state, lv_pct(30));
    lv_obj_set_style_bg_color(pane_state, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_state, 5, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_state, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_state, 0, 0);

    lv_obj_t *de1_state_label;
    de1_state_value = view_field_create(pane_state, &de1_state_label, "State", "--");
    view_field_set_value(de1_state_value, "idle", NULL, NULL);
    lv_obj_set_grid_cell(de1_state_label, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 0, 1);
    lv_obj_set_grid_cell(de1_state_value, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, 0, 1);

    lv_obj_t *de1_temp_head_lbl;
    de1_temp_head_value = view_field_create(pane_state, &de1_temp_head_lbl, "Head Temp", "--");
    double temp = 88;
    view_field_set_value(de1_temp_head_value, NULL, &temp, " C");
    lv_obj_set_grid_cell(de1_temp_head_lbl, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    lv_obj_set_grid_cell(de1_temp_head_value, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, 1, 1);
}
