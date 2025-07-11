#include "header.h"
#include "ui/fonts/roboto_regular_16.h"

static lv_obj_t *pane_header, *lbl_title;

void header_create(lv_obj_t *screen, const char *title)
{
    pane_header = lv_obj_create(screen);
    lv_obj_set_style_border_width(pane_header, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(pane_header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(pane_header, lv_color_hex(0xaaaaaa), LV_PART_MAIN);
    lv_obj_set_layout(pane_header, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(pane_header, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lbl_title = (pane_header);
    lv_label_set_text(lbl_title, title);
    lv_obj_set_style_text_font(lbl_title, &roboto_regular_16, LV_PART_MAIN);
}