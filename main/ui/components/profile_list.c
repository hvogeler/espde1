#include "profile_list.h"
#include "lvgl.h"
#include "esp_log.h"
#include "../../de1/profile.h"

static const char *TAG = "profile_list";
static lv_obj_t *profile_item, *lbl_name, *lbl_select;

static void profile_item_cb(lv_event_t *e)
{
    ESP_LOGI(TAG, "Profile Item Pressed");
}

void make_profile_item(int profile_idx, lv_obj_t *parent)
{
    profile_t *profile = profiles_get_profile(profile_idx);
    ESP_LOGI(TAG, "Adding '%s' to list", profile->name);
    char buf[MAX_PROFILE_NAME_LEN] = {0};
    trim_string(profile->name, buf, 30);

    profile_item = lv_obj_create(parent);
    lv_obj_set_layout(profile_item, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(profile_item, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(profile_item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_user_data(profile_item, (void *)(intptr_t)profile_idx);
    lv_obj_set_style_text_font(profile_item, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(profile_item, lv_color_hex(0xffff55), LV_PART_MAIN | LV_STATE_DEFAULT);

    lbl_name = lv_label_create(profile_item);
    lv_label_set_text_fmt(lbl_name, "-- %s --", buf);

    lbl_select = lv_label_create(profile_item);
    lv_label_set_text_fmt(lbl_select, "( )", buf);
    lv_obj_add_flag(lbl_select, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(lbl_select, profile_item_cb, LV_EVENT_PRESSED, NULL);

    // lv_obj_t *file_btn = lv_list_add_button(file_list, NULL, buf);
    // lv_obj_set_style_bg_color(file_btn, lv_color_black(), LV_PART_MAIN);
    // lv_obj_set_style_bg_color(file_btn, lv_color_hex(0x007777), LV_PART_MAIN | LV_PART_SELECTED);

    return profile_item;
}

void make_profile_list(lv_obj_t *parent) {
    for (int i=0; i<profile_idx; i++) {
        
    }
}
