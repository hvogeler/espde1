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
    lv_obj_set_scrollbar_mode(pane_shot, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_flex_grow(pane_shot, 1, LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_shot, 5, LV_PART_MAIN);
    lv_obj_set_width(pane_shot, LV_PCT(100));
    lv_obj_set_style_bg_color(pane_shot, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_radius(pane_shot, 0, 0);
    lv_obj_set_style_border_width(pane_shot, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_shot, 0, LV_PART_MAIN);

    int32_t pane_shot_width = lv_obj_get_width(pane_shot);
    ESP_LOGI(TAG, "pane_shot width: %d", pane_shot_width);

    lv_obj_t *chart = create_realtime_chart(pane_shot);
    lv_obj_t *yaxis = create_y_axis(pane_shot, chart);
}