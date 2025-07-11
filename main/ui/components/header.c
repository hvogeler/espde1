#include "header.h"
#include "ui/fonts/roboto_regular_16.h"
#include "ui/fonts/roboto_regular_20.h"
#include "ui/fonts/roboto_bold_40.h"
#include "../navi.h"

static lv_obj_t *pane_header, *lbl_title, *lbl_back, *lbl_next;
static lv_obj_t *btn_back, *btn_next;

lv_obj_t *header_create(lv_obj_t *screen, const char *title)
{
    pane_header = lv_obj_create(screen);
    lv_obj_set_height(pane_header, LV_SIZE_CONTENT);
    lv_obj_set_width(pane_header, lv_pct(100));
    lv_obj_set_style_pad_all(pane_header, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_header, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_header, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(pane_header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(pane_header, lv_color_hex(0xaaaaaa), LV_PART_MAIN);
    lv_obj_set_layout(pane_header, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(pane_header, LV_FLEX_FLOW_ROW);

    lv_obj_set_flex_align(pane_header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    btn_back = lv_button_create(pane_header);
    lv_obj_add_event_cb(btn_back, navi_previous_screen, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_text_font(btn_back, &roboto_regular_16, LV_PART_MAIN);
    lbl_back = lv_label_create(btn_back);
    lv_label_set_text(lbl_back, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(lbl_back, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_pad_top(lbl_back, 5, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(lbl_back, lv_color_hex(0x555555), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl_back, &roboto_regular_20, LV_PART_MAIN);

    lbl_title = lv_label_create(pane_header);
    lv_obj_set_style_text_color(lbl_title, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_label_set_text(lbl_title, title);
    lv_obj_set_style_text_font(lbl_title, &roboto_regular_16, LV_PART_MAIN);

    btn_next = lv_btn_create(pane_header);
        lv_obj_add_event_cb(btn_next, navi_next_screen, LV_EVENT_CLICKED, NULL);

    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x000000), LV_PART_MAIN);
    lbl_next = lv_label_create(btn_next);
    lv_obj_set_style_text_color(lbl_next, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_label_set_text(lbl_next, LV_SYMBOL_RIGHT);
    lv_obj_set_style_pad_top(lbl_next, 5, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(lbl_next, lv_color_hex(0x555555), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl_next, &roboto_regular_20, LV_PART_MAIN);

    // lv_obj_set_style_pad_all(lbl_title, 0, LV_PART_MAIN);
    // lv_obj_set_style_margin_all(lbl_title, 1, LV_PART_MAIN);
    // lv_obj_set_style_text_font(lbl_title, &roboto_regular_16, LV_PART_MAIN);

    return pane_header;
}