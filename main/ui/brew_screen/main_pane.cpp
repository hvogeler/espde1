#include "main_pane.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "esp_heap_trace.h"
#include "cJSON.h"

#include "ui/fonts/roboto_bold_40.h"
#include "ui/fonts/roboto_bold_60.h"
#include "ui/fonts/roboto_regular_16.h"

#include "profile_pane.h"
#include "state_pane.h"
#include "shot_pane.h"

extern "C"
{
#include "../../util.h"
#include "ui/components/header.hpp"
#include "ui/components/button_style.h"
#include "../colors.h"
#include "../../ble.h"
#include "../../de1/machine/de1_state.h"
#include "../../de1/machine/de1_machine.h"
}

static const char *TAG = "main_pane";

#define MAX_FILE_NAMES 256
#define PROFILE_IDX_PROP ()

static char *TITLE = "Espresso";
static lv_obj_t *pane_main, *pane_profile_buttons;
static lv_obj_t *pane_brew = NULL;
static lv_obj_t *lbl_header = NULL;
static lv_obj_t *pane_state_shot = NULL;
lv_obj_t *pane_profile = NULL;
static lv_obj_t *profile_btns[10];
static int last_profile_btns_idx = -1;

static void make_pane_brew();

static void brew_screen_loading(lv_event_t *e)
{
    ESP_LOGI(TAG, "BREW SCREEN about to load");
    int profiles_found_count = 0;
    if (profiles_lock(1000))
    {
        int *sel_profs = profiles_get_selected(&profiles_found_count);
        ESP_LOGI(TAG, "%d profiles selected", profiles_found_count);
        profiles_found_count = profiles_found_count > MAX_SELECTED_PROFILES ? MAX_SELECTED_PROFILES : profiles_found_count;
        make_profile_buttons(sel_profs, profiles_found_count);
        heap_caps_free(sel_profs);
        // lv_obj_t *screen = lv_event_get_target(e);
        display_active_profile(profiles_get_active_profile_content());
        profiles_unlock();
    }
}

void make_pane_brew()
{
    pane_brew = lv_obj_create(pane_main);
    lv_obj_set_layout(pane_brew, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(pane_brew, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_flex_grow(pane_brew, 1, LV_PART_MAIN);
    lv_obj_set_style_pad_gap(pane_brew, 0, LV_PART_MAIN);
    lv_obj_set_width(pane_brew, lv_pct(100));
    lv_obj_set_style_bg_color(pane_brew, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_brew, 0, LV_PART_MAIN);
    // lv_obj_set_style_pad_top(pane_brew, 5, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_brew, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_brew, 0, 0);
    lv_obj_set_style_border_width(pane_brew, CLR_SEPERATOR_WIDTH, LV_PART_MAIN);
    lv_obj_set_style_border_side(pane_brew, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
    lv_obj_set_style_border_color(pane_brew, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
}

lv_obj_t *make_brew_screen(lv_obj_t *screen)
{
    lv_obj_add_event_cb(screen, brew_screen_loading, LV_EVENT_SCREEN_LOAD_START, NULL);
    lv_obj_set_style_bg_color(screen, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(screen, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);

    // lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);

    lbl_header = header_create(screen, TITLE);
    // lv_obj_t *header = header_create(screen, TITLE);
    // lv_obj_set_style_height(header, 20, LV_PART_MAIN);

    pane_main = lv_obj_create(screen);
    lv_obj_set_width(pane_main, lv_pct(100));
    lv_obj_set_style_pad_top(pane_main, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(pane_main, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(pane_main, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_main, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(pane_main, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_main, 1, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_main, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_main, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(pane_main, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_main, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_main, 0, 0);

    pane_profile_buttons = lv_obj_create(pane_main);
    lv_obj_set_scrollbar_mode(pane_profile_buttons, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_width(pane_profile_buttons, lv_pct(100));
    lv_obj_set_height(pane_profile_buttons, lv_pct(15));
    lv_obj_set_style_pad_all(pane_profile_buttons, 0, LV_PART_MAIN);
    // lv_obj_set_style_pad_bottom(pane_profile_buttons, 2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_profile_buttons, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(pane_profile_buttons, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_profile_buttons, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_profile_buttons, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(pane_profile_buttons, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_text_color(pane_profile_buttons, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_profile_buttons, 0, LV_PART_MAIN);
    // lv_obj_set_style_margin_bottom(pane_profile_buttons, 0, LV_PART_MAIN);

    // lv_obj_set_style_margin_bottom(pane_profile_buttons, 5, LV_PART_MAIN);

    // lv_obj_set_style_border_width(pane_profile_buttons, CLR_SEPERATOR_WIDTH, LV_PART_MAIN);
    // lv_obj_set_style_border_side(pane_profile_buttons, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    // lv_obj_set_style_border_color(pane_profile_buttons, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    make_pane_brew();
    make_profile_pane(pane_brew);
    pane_state_shot = lv_obj_create(pane_brew);
    lv_obj_set_flex_flow(pane_state_shot, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_state_shot, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_flex_grow(pane_state_shot, 1, LV_PART_MAIN);
    lv_obj_set_height(pane_state_shot, LV_PCT(100));

    lv_obj_set_style_radius(pane_state_shot, 0, 0);
    lv_obj_set_style_bg_color(pane_state_shot, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_state_shot, 5, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_state_shot, 0, LV_PART_MAIN);
    sp_make_state_pane(pane_state_shot);
    shot_make_pane(pane_state_shot);
    return lbl_header;
}

void mp_activate_active_profile(int profile_id)
{
    profiles_set_active_profile(profile_id);
    display_active_profile(profiles_get_active_profile_content());
    int count = 0;
    int *profile_idxs = profiles_get_selected(&count);
    if (profile_idxs)
    {
        make_profile_buttons(profile_idxs, count);
        heap_caps_free(profile_idxs);
    }
    profiles_unlock();

    if (de1_machine_lock(1000, "main_pane-1"))
    {
        de1_set_state(DE1_STATE_IDLE);
        de1_machine_unlock();
    }
}

static void profile_button_click_handler(lv_event_t *e)
{
    ESP_LOGI(TAG, "******************* profile_button_click_handler() *****************");
    lv_obj_t *profile_btn = static_cast<lv_obj_t *>(lv_event_get_target(e));
    int profile_id = (int)(intptr_t)lv_obj_get_user_data(profile_btn);
    if (profiles_lock(1000))
    {
        if (!is_valid_profile_id(profile_id))
        {
            ESP_LOGE(TAG, "Profile ID %d invalid", profile_id);
            return;
        }

        mp_activate_active_profile(profile_id);
    }
}

void make_profile_buttons(const int *profile_indexes, int len)
{
    for (int i = 0; i <= last_profile_btns_idx; i++)
    {
        // ESP_LOGI(TAG, "Delete button %d", i);
        lv_obj_delete(profile_btns[i]);
    }
    last_profile_btns_idx = -1;

    if (profile_indexes == NULL)
    {
        return;
    }

    for (int i = 0; i < len; i++)
    {
        profile_t *prof = profiles_get_profile(profile_indexes[i]);
        if (prof != NULL)
        {
            uint32_t btn_color = CLR_DEFAULT_BG;
            if (prof->isActive)
            {
                btn_color = CLR_BUTTON_ACTIVE;
            }

            // ESP_LOGI(TAG, "%d", i);
            lv_obj_t *btn = lv_button_create(pane_profile_buttons);
            static lv_style_t default_style, pressed_style;
            make_default_style(&default_style);
            make_pressed_style(&pressed_style);
            lv_obj_remove_style_all(btn);
            lv_obj_add_style(btn, &default_style, LV_STATE_DEFAULT);
            lv_obj_add_style(btn, &pressed_style, LV_STATE_PRESSED);

            lv_obj_set_width(btn, lv_pct((100 / len) - 1));
            lv_obj_set_height(btn, lv_pct(100));
            lv_obj_set_style_bg_color(btn, lv_color_hex(btn_color), LV_PART_MAIN);
            lv_obj_set_user_data(btn, (void *)(intptr_t)profile_indexes[i]);
            lv_obj_add_event_cb(btn, profile_button_click_handler, LV_EVENT_CLICKED, NULL);

            lv_obj_t *lbl = lv_label_create(btn);
            lv_obj_set_width(lbl, lv_pct(95));
            // lv_obj_set_style_bg_color(lbl, lv_color_hex(btn_color), LV_PART_MAIN);
            // lv_obj_set_style_pad_all(lbl, 0, LV_PART_MAIN);
            char *prof_name = extract_filename(prof->name);
            lv_label_set_text(lbl, prof_name);
            free(prof_name);
            lv_label_set_long_mode(lbl, LV_LABEL_LONG_MODE_WRAP);
            lv_obj_center(lbl);
            profile_btns[++last_profile_btns_idx] = btn;
        }
    }
}
