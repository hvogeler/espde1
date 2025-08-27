#include "shot_pane.h"
#include "esp_log.h"
#include "../../de1/profile.h"
#include "../../de1/profile_content.h"
#include "../../de1/de1_machine.h"
#include "../components/view_field.h"
#include "../components/shot_chart.h"
#include "../colors.h"

static const char *TAG = "shot_pane";
lv_obj_t *pane_shot = NULL;

void shot_make_pane(lv_obj_t *parent)
{
    pane_shot = lv_obj_create(parent);
    lv_obj_set_style_flex_grow(pane_shot, 1, LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_shot, 5, LV_PART_MAIN);
    lv_obj_set_width(pane_shot, LV_PCT(100));
    lv_obj_set_style_bg_color(pane_shot, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_radius(pane_shot, 0, 0);
    lv_obj_set_style_border_width(pane_shot, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_shot, 0, LV_PART_MAIN);

    create_realtime_chart(pane_shot);
    // lv_obj_t *tmplbl = lv_label_create(pane_shot);
    // lv_obj_set_style_bg_color(tmplbl, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    // lv_obj_set_style_radius(tmplbl, 0, 0);
    // lv_obj_set_style_border_width(tmplbl, 0, LV_PART_MAIN);
    // lv_obj_set_style_pad_all(tmplbl, 0, LV_PART_MAIN);
    // lv_obj_set_style_text_color(tmplbl, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    // lv_label_set_text(tmplbl, "Hello World!");
    // lv_obj_center(tmplbl);
}