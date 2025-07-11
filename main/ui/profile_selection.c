#include "profile_selection.h"
#include "../de1/profile.h"
#include "../util.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "ui/fonts/roboto_bold_40.h"
#include "ui/fonts/roboto_bold_60.h"
#include "ui/fonts/roboto_regular_16.h"

static const char *TAG = "view01";

// static lv_obj_t *lbl_weight, *lbl_battery;
// static lv_obj_t *lbl_unit, *lbl_timer, *lbl_seconds;
// static lv_obj_t *btn_connect, *btn_tare, *btn_timer;
// static lv_obj_t *lbl_connect, *lbl_tare, *lbl_reset;
// static lv_obj_t *img_battery;
// static lv_style_t style_pane, style_btn;

// static bool on = false;
// bool is_on()
// {
//     return on;
// }

// void toggle_on()
// {
//     ESP_LOGI(TAG, "%s Pressed", is_on() ? "OFF" : "ON");

//     on = !on;
//     if (lvgl_port_lock(1000))
//     {
//         lv_label_set_text(lbl_connect, is_on() ? "OFF" : "ON");
//         lvgl_port_unlock();
//     }
// }

#define MAX_FILE_NAMES 256
#define PROFILE_IDX_PROP ()

static lv_obj_t *file_list;
// static lv_obj_t *file_btns[MAX_FILE_NAMES];
// static char *filenames[MAX_FILE_NAMES];
// static int file_btns_idx = 0;

void make_profile_selection_view()
{
    // setup screen
    lv_obj_t *screen = lv_scr_act();

    /* Task lock */
    lvgl_port_lock(1000);

    // lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(lv_screen_active(), lv_color_hex(0xffffff), LV_PART_MAIN);

    file_list = lv_list_create(screen);
    // lv_obj_set_flex_grow(file_list, 1);
    lv_obj_set_height(file_list, lv_pct(100));
    lv_obj_set_width(file_list, lv_pct(50));
    lv_obj_set_style_bg_color(file_list, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_color(file_list, lv_color_hex(0x888888), LV_PART_MAIN);

    lvgl_port_unlock();
}

static void file_btn_cb(lv_event_t *e)
{
    ESP_LOGI(TAG, "profile item pressed");
    if (lv_event_get_code(e) == LV_EVENT_PRESSED)
    {
        lv_obj_t *btn = lv_event_get_target(e);

        // Get the stored integer
        int profile_id = (int)(intptr_t)lv_obj_get_user_data(btn);

        profile_t *profile = profiles_get_profile(profile_id);
        bool new_selected = profile->isSelected ? false : true;
        profiles_set_selected(profile_id, new_selected);
        if (new_selected)
        {
            ESP_LOGI(TAG, "SELECT Profile %s", profile->name);
            char buf[MAX_PROFILE_NAME_LEN + 4] = {0};
            trim_string(profile->name, buf, 30);
            strcat(buf, " (*)");
            lv_obj_t *btn_lbl = lv_obj_get_child(btn, 0);
            lv_label_set_text(btn_lbl, buf);
        }
        else
        {
            ESP_LOGI(TAG, "DE-SELECT Profile %s", profile->name);
            lv_obj_t *btn_lbl = lv_obj_get_child(btn, 0);
            char buf[MAX_PROFILE_NAME_LEN + 4] = {0};
            trim_string(profile->name, buf, 30);
            lv_label_set_text(btn_lbl, buf);
        }

        ESP_LOGI(TAG, "Button clicked! Profile IDX: %d, name: %s", profile_id, profile != NULL ? profile->name : "NO PROFILE FOR IDX");
    }
}

void add_profile_item(int profile_idx)
{

    if (lvgl_port_lock(1000))
    {
        profile_t *profile = profiles_get_profile(profile_idx);
        ESP_LOGI(TAG, "Adding '%s' to list", profile->name);
        char buf[MAX_PROFILE_NAME_LEN] = {0};
        trim_string(profile->name, buf, 30);
        lv_obj_t *file_btn = lv_list_add_button(file_list, NULL, buf);
        lv_obj_set_user_data(file_btn, (void *)(intptr_t)profile_idx);
        lv_obj_add_event_cb(file_btn, file_btn_cb, LV_EVENT_PRESSED, NULL);
        lv_obj_set_style_text_font(file_btn, &roboto_regular_16, LV_PART_MAIN);
        lv_obj_set_style_bg_color(file_btn, lv_color_black(), LV_PART_MAIN);
        // lv_obj_set_style_bg_color(file_btn, lv_color_hex(0x007777), LV_PART_MAIN | LV_PART_SELECTED);
        lv_obj_set_style_text_color(file_btn, lv_color_hex(0xffffff), LV_PART_MAIN);
        lvgl_port_unlock();
    }
}

// void add_filename(char *fn)
// {
//     if (filenames_cursor >= MAX_FILE_NAMES || fn == NULL)
//     {
//         return;
//     }

//     if (lvgl_port_lock(1000))
//     {
//         ESP_LOGI(TAG, "fn = %s", fn);
//         char *tmp = lv_strndup(fn, lv_strlen(fn));
//         filenames[filenames_cursor] = tmp;
//         if (tmp != NULL)
//         {
//             ESP_LOGI(TAG, "Adding '%s' to list", tmp);
//             lv_obj_t *file_btn = lv_list_add_button(file_list, LV_SYMBOL_FILE, tmp);
//             file_btns[filenames_cursor] = file_btn;
//             filenames_cursor++;
//         }
//         lvgl_port_unlock();
//     }
// }