#include "view_field.h"
#include <stdio.h>
#include "../colors.h"

void view_field_create(lv_obj_t *parent, view_field_config_t *cfg)
{
    // --------- field ----------
    // lv_obj_t *field = lv_obj_create(parent);

    // lv_obj_set_layout(field, LV_LAYOUT_FLEX);
    // lv_obj_set_flex_flow(field, LV_FLEX_FLOW_ROW);
    // lv_obj_set_flex_align(field, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_ALIGN_CENTER);
    // lv_obj_set_style_border_width(field, 0, LV_PART_MAIN);
    // lv_obj_set_width(field, LV_SIZE_CONTENT);
    // lv_obj_set_height(field, LV_SIZE_CONTENT);
    // lv_obj_set_style_bg_color(field, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    // lv_obj_set_style_pad_all(field, 0, LV_PART_MAIN);
    // lv_obj_set_style_pad_row(field, 0, 0);
    lv_obj_t *view_field = lv_label_create(parent);
    lv_obj_set_layout(view_field, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(view_field, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(view_field, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // --------- label ----------
    lv_obj_t *field_lbl = lv_label_create(view_field);

    lv_obj_set_style_pad_all(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_margin_right(field_lbl, 5, LV_PART_MAIN);
    lv_obj_set_style_margin_bottom(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_border_color(field_lbl, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(field_lbl, &lv_font_montserrat_14, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(field_lbl, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(field_lbl, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_text_color(field_lbl, lv_color_hex(CLR_TEXT_DIM), LV_PART_MAIN);
    lv_label_set_text(field_lbl, cfg->lbl);
    // lv_obj_set_grid_cell(field_lbl, LV_GRID_ALIGN_END, cfg->col, 1, LV_GRID_ALIGN_CENTER, cfg->row, 1);

    // value
    lv_obj_t *field_value = lv_label_create(view_field);
    lv_obj_set_style_pad_all(field_value, 0, LV_PART_MAIN);
    lv_obj_set_width(field_value, cfg->width_in_pixel);
    lv_label_set_long_mode(field_value, LV_LABEL_LONG_CLIP);
    // lv_obj_set_style_margin_right(field_value, 10, LV_PART_MAIN);
    // lv_obj_set_style_margin_left(field_value, 10, LV_PART_MAIN);
    // lv_obj_set_style_border_color(field_value, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(field_value, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(field_value, &lv_font_montserrat_14, LV_PART_MAIN);

    lv_obj_set_style_bg_opa(field_value, LV_OPA_TRANSP, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(field_value, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_text_color(field_value, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    // lv_obj_set_width(field_value, lv_pct(100));
    // lv_obj_set_style_flex_grow(field_value, 1, LV_PART_MAIN);
    // lv_obj_set_grid_cell(field_value, LV_GRID_ALIGN_START, cfg->col + 1, 1, LV_GRID_ALIGN_CENTER, cfg->row, 1);

    cfg->lbl_child = field_lbl;
    cfg->value_child = field_value;
}

void view_field_set_value(lv_obj_t *field, char *str_value, double *num_value, char *unit, char *ptempl)
{
    const char *templ = ptempl ? ptempl : "%.1f";
    char buf[32];
    if (num_value)
    {
        snprintf(buf, sizeof(buf), templ, *num_value);
        if (field)
        {

            lv_label_set_text_fmt(field, "%3s %s", buf, unit != NULL ? unit : "");
        }
        goto finally;
    }
    if (str_value)
    {
        if (field)
        {

            lv_label_set_text_fmt(field, "%3s %s", str_value, unit != NULL ? unit : "");
        }
        goto finally;
    }
finally:
    return;
}