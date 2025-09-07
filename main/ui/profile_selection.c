#include "profile_selection.h"
#include "../de1/profile.h"
#include "../util.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "ui/fonts/roboto_bold_40.h"
#include "ui/fonts/roboto_bold_60.h"
#include "ui/fonts/roboto_regular_16.h"
#include "ui/components/header.h"
#include "colors.h"
// #include "esp_heap_trace.h"

static const char *TAG = "profile_selection";
static char *TITLE = "Profile Selection";

#define MAX_FILE_NAMES 256
#define PROFILE_IDX_PROP ()

static lv_obj_t *pane_main = NULL;
static lv_obj_t *lbl_header = NULL;

void profile_selection_get_header()
{
}

lv_obj_t *make_profile_selection_screen(lv_obj_t *screen)
{
    if (pane_main != NULL)
    {
        lv_obj_delete(pane_main);
    }

    // lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(screen, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(screen, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);

    // lv_obj_t *header = header_create(screen, TITLE);
    lbl_header = header_create(screen, TITLE);

    pane_main = lv_obj_create(screen);
    lv_obj_set_width(pane_main, lv_pct(100));
    lv_obj_set_height(pane_main, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_ver(pane_main, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(pane_main, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_main, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(pane_main, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_main, 1, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_main, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_main, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(pane_main, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_main, 0, LV_PART_MAIN);
    return lbl_header;
}

static void file_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        lv_obj_t *profile_item = lv_event_get_target(e);

        // Get the stored integer
        int profile_id = (int)(intptr_t)lv_obj_get_user_data(profile_item);

        if (profiles_lock(1000))
        {
            profile_t *profile = profiles_get_profile(profile_id);
            bool new_selected = profile->isSelected ? false : true;
            profiles_set_selected(profile_id, new_selected);
            if (new_selected)
            {
                ESP_LOGI(TAG, "SELECT Profile %s", profile->name);
                lv_obj_t *lbl_selected = lv_obj_get_child(profile_item, 1);
                lv_label_set_text(lbl_selected, LV_SYMBOL_OK);
            }
            else
            {
                ESP_LOGI(TAG, "DE-SELECT Profile %s", profile->name);
                lv_obj_t *lbl_selected = lv_obj_get_child(profile_item, 1);
                lv_label_set_text(lbl_selected, LV_SYMBOL_BULLET);
            }
            profiles_unlock();
        }

        // ESP_LOGI(TAG, "Button clicked! Profile IDX: %d, name: %s", profile_id, profile != NULL ? profile->name : "NO PROFILE FOR IDX");
    }
}

// Note: This function is meant to be called within the context of a locked profile
void add_profile_item(int profile_idx)
{
    lv_obj_t *profile_item, *lbl_name, *lbl_select;
    if (pane_main == NULL)
        return;

    // if (profiles_lock(1000))
    // {
    profile_t *profile = profiles_get_profile(profile_idx);
    // ESP_LOGI(TAG, "Adding '%s' to list", profile->name);
    char buf[MAX_PROFILE_NAME_LEN] = {0};
    trim_string(profile->name, buf, 50);

    if (lvgl_port_lock(0))
    {
        profile_item = lv_obj_create(pane_main);
        lv_obj_set_layout(profile_item, LV_LAYOUT_FLEX);
        lv_obj_set_flex_flow(profile_item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(profile_item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_bg_color(profile_item, lv_color_hex(CLR_LIST_ITEM_BG), LV_PART_MAIN);
        lv_obj_set_style_pad_left(profile_item, 10, LV_PART_MAIN);
        lv_obj_set_style_pad_ver(profile_item, 10, LV_PART_MAIN);
        lv_obj_set_height(profile_item, LV_SIZE_CONTENT);
        lv_obj_set_width(profile_item, lv_pct(100));
        lv_obj_set_user_data(profile_item, (void *)(intptr_t)profile_idx);
        lv_obj_set_style_border_width(profile_item, 0, LV_PART_MAIN);
        lv_obj_add_event_cb(profile_item, file_btn_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(profile_item, LV_OBJ_FLAG_CLICKABLE);

        lbl_name = lv_label_create(profile_item);
        lv_label_set_text(lbl_name, buf);
        lv_obj_set_style_width(lbl_name, lv_pct(70), LV_PART_MAIN);
        lv_obj_set_style_text_font(lbl_name, &lv_font_montserrat_14, LV_PART_MAIN);
        lv_obj_set_style_text_color(lbl_name, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);

        lbl_select = lv_label_create(profile_item);
        if (profile->isSelected)
        {
            lv_label_set_text(lbl_select, LV_SYMBOL_OK);
        }
        else
        {
            lv_label_set_text(lbl_select, LV_SYMBOL_BULLET);
        }
        lv_obj_set_style_text_align(lbl_select, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
        lv_obj_set_style_width(lbl_select, lv_pct(20), LV_PART_MAIN);
        lv_obj_set_style_text_font(lbl_select, &lv_font_montserrat_14, LV_PART_MAIN);
        lv_obj_set_style_text_color(lbl_select, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);

        lvgl_port_unlock();
        // }
        // profiles_unlock();
    }
}
