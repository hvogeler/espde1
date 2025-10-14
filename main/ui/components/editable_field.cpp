#include "editable_field.h"
#include <stdio.h>
#include "../colors.h"

lv_obj_t *editable_field_create(lv_obj_t *parent, field_config_t *params)
{
    char *lbl = params->lbl;
    char *str_value = params->str_value;
    double *num_value = params->num_value;
    char *unit = params->unit;

    // --------- field ----------
    lv_obj_t *field = lv_obj_create(parent);

    lv_obj_set_layout(field, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(field, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_border_width(field, 0, LV_PART_MAIN);
    lv_obj_set_width(field, lv_pct(100));
    lv_obj_set_height(field, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(field, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(field, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_row(field, 0, 0);

    // --------- label ----------
    lv_obj_t *field_lbl = lv_label_create(field);

    lv_obj_set_style_pad_all(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_margin_bottom(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_border_color(field_lbl, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(field_lbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_color(field_lbl, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_text_color(field_lbl, lv_color_hex(CLR_TEXT_DIM), LV_PART_MAIN);
    lv_label_set_text(field_lbl, lbl);

    // --------- value widget ----------
    lv_obj_t *value_widget = lv_obj_create(field);

    lv_obj_set_layout(value_widget, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(value_widget, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(value_widget, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_border_color(value_widget, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(value_widget, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(value_widget, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(value_widget, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(value_widget, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(value_widget, 5, LV_PART_MAIN);
    // lv_obj_set_style_margin_right(value_widget, 10, LV_PART_MAIN);
    lv_obj_set_width(value_widget, lv_pct(100));
    lv_obj_set_height(value_widget, LV_SIZE_CONTENT);

    // minus
    lv_obj_t *minus = lv_label_create(value_widget);
    lv_obj_set_style_border_color(minus, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(minus, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(minus, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(minus, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(minus, lv_color_hex(CLR_BUTTON_INACTIVE), LV_PART_MAIN);
    // lv_obj_set_style_margin_right(minus, 5, LV_PART_MAIN);
    lv_obj_set_style_margin_left(minus, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(minus, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(minus, 5, LV_PART_MAIN);
    lv_obj_set_style_text_color(minus, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_label_set_text(minus, LV_SYMBOL_MINUS);
    if (params->field_btn_cb)
    {
        lv_obj_set_user_data(minus, (void *)(intptr_t)params->id_minus);
        lv_obj_add_event_cb(minus, params->field_btn_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(minus, LV_OBJ_FLAG_CLICKABLE);
    }

    // value
    lv_obj_t *field_value = lv_label_create(value_widget);
    lv_obj_set_style_pad_all(field_value, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(field_value, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(field_value, 5, LV_PART_MAIN);
    // lv_obj_set_style_margin_right(field_value, 10, LV_PART_MAIN);
    // lv_obj_set_style_margin_left(field_value, 10, LV_PART_MAIN);
    lv_obj_set_style_border_color(field_value, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(field_value, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(field_value, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(field_value, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(field_value, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_text_color(field_value, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    // lv_obj_set_width(field_value, lv_pct(100));
    lv_obj_set_style_flex_grow(field_value, 1, LV_PART_MAIN);

    // plus
    lv_obj_t *plus = lv_label_create(value_widget);
    lv_obj_set_style_border_color(plus, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(plus, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(plus, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(plus, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(plus, lv_color_hex(CLR_BUTTON_INACTIVE), LV_PART_MAIN);
    lv_obj_set_style_text_color(plus, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_pad_ver(plus, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(plus, 5, LV_PART_MAIN);
    // lv_obj_set_style_margin_left(plus, 5, LV_PART_MAIN);
    lv_label_set_text(plus, LV_SYMBOL_PLUS);
    if (params->field_btn_cb)
    {
        lv_obj_set_user_data(plus, (void *)(intptr_t)params->id_plus);
        lv_obj_add_event_cb(plus, params->field_btn_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(plus, LV_OBJ_FLAG_CLICKABLE);
    }
    char buf[32];
    if (num_value)
    {
        snprintf(buf, sizeof(buf), "%.0f", *num_value);
        if (field_value)
        {
            lv_label_set_text_fmt(field_value, "%s%s", buf, unit != NULL ? unit : "");
        }
        goto finally;
    }
    if (str_value)
    {
        if (field_value)
        {
            lv_label_set_text_fmt(field_value, "%s%s", str_value, unit != NULL ? unit : "");
        }
        goto finally;
    }

finally:
    return field_value;
}

void field_set_field_value(lv_obj_t *field, char *str_value, double *num_value, char *pfmt, char *unit)
{
    char buf[32];
    if (num_value)
    {
        if (pfmt)
        {
            snprintf(buf, sizeof(buf), pfmt, *num_value);
        }
        else
        {
            snprintf(buf, sizeof(buf), "%.0f", *num_value);
        }

        if (field)
        {

            lv_label_set_text_fmt(field, "%s%s", buf, unit != NULL ? unit : "");
        }
        goto finally;
    }
    if (str_value)
    {
        if (field)
        {
            lv_label_set_text_fmt(field, "%s%s", str_value, unit != NULL ? unit : "");
        }
        goto finally;
    }
finally:
    return;
}