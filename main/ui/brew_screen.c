#include "brew_screen.h"
#include "../de1/profile.h"
#include "../de1/profile_content.h"
#include "../util.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "ui/fonts/roboto_bold_40.h"
#include "ui/fonts/roboto_bold_60.h"
#include "ui/fonts/roboto_regular_16.h"
#include "ui/components/header.h"
#include "esp_heap_trace.h"
#include "colors.h"

static const char *TAG = "brew_screen";

#define MAX_FILE_NAMES 256
#define PROFILE_IDX_PROP ()

static char *TITLE = "Brew";
static lv_obj_t *pane_main, *pane_profile_buttons;
static lv_obj_t *pane_brew = NULL;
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
        lv_obj_t *screen = lv_event_get_target(e);
        display_active_profile(profiles_get_active_profile_content());
        profiles_unlock();
    }
}

void make_pane_brew()
{
    pane_brew = lv_obj_create(pane_main);
    lv_obj_set_style_flex_grow(pane_brew, 1, LV_PART_MAIN);
    lv_obj_set_width(pane_brew, lv_pct(100));
    lv_obj_set_style_bg_color(pane_brew, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_brew, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_brew, 0, LV_PART_MAIN);
}

void make_brew_screen(lv_obj_t *screen)
{
    lv_obj_add_event_cb(screen, brew_screen_loading, LV_EVENT_SCREEN_LOAD_START, NULL);
    lv_obj_set_style_bg_color(screen, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(screen, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);

    // lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);

    header_create(screen, TITLE);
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

    pane_profile_buttons = lv_obj_create(pane_main);
    lv_obj_set_scrollbar_mode(pane_profile_buttons, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_width(pane_profile_buttons, lv_pct(100));
    lv_obj_set_height(pane_profile_buttons, lv_pct(15));
    lv_obj_set_style_pad_all(pane_profile_buttons, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(pane_profile_buttons, 5, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_profile_buttons, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_layout(pane_profile_buttons, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_profile_buttons, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_profile_buttons, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(pane_profile_buttons, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_text_color(pane_profile_buttons, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_profile_buttons, 0, LV_PART_MAIN);
    // lv_obj_set_style_margin_bottom(pane_profile_buttons, 5, LV_PART_MAIN);

    // lv_obj_set_style_border_width(pane_profile_buttons, CLR_SEPERATOR_WIDTH, LV_PART_MAIN);
    // lv_obj_set_style_border_side(pane_profile_buttons, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    // lv_obj_set_style_border_color(pane_profile_buttons, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    make_pane_brew();
}

static void profile_button_click_handler(lv_event_t *e)
{
    lv_obj_t *profile_btn = lv_event_get_target(e);
    int profile_id = (int)(intptr_t)lv_obj_get_user_data(profile_btn);
    if (profiles_lock(1000))
    {
        if (!is_valid_profile_id(profile_id))
        {
            ESP_LOGE(TAG, "Profile ID %d invalid", profile_id);
            return;
        }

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
            uint32_t btn_color = CLR_BUTTON_INACTIVE;
            if (prof->isActive)
            {
                btn_color = CLR_BUTTON_ACTIVE;
            }

            // ESP_LOGI(TAG, "%d", i);
            lv_obj_t *btn = lv_button_create(pane_profile_buttons);
            lv_obj_set_width(btn, lv_pct((100 / len) - 1));
            lv_obj_set_height(btn, lv_pct(100));
            lv_obj_set_style_bg_color(btn, lv_color_hex(btn_color), LV_PART_MAIN);
            lv_obj_set_user_data(btn, (void *)(intptr_t)profile_indexes[i]);
            lv_obj_add_event_cb(btn, profile_button_click_handler, LV_EVENT_CLICKED, NULL);

            lv_obj_t *lbl = lv_label_create(btn);
            lv_obj_set_width(lbl, lv_pct(95));
            lv_obj_set_style_bg_color(lbl, lv_color_hex(btn_color), LV_PART_MAIN);
            lv_obj_set_style_pad_all(lbl, 0, LV_PART_MAIN);
            lv_label_set_text(lbl, prof->name);
            lv_label_set_long_mode(lbl, LV_LABEL_LONG_MODE_WRAP);
            lv_obj_center(lbl);
            profile_btns[++last_profile_btns_idx] = btn;
        }
    }
}

static void display_select_profile()
{
    lv_obj_t *card = lv_obj_create(pane_brew);
    lv_obj_set_layout(card, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(card, LV_SIZE_CONTENT);
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_border_width(card, 0, LV_PART_MAIN);
    lv_obj_t *lbl_no_data = lv_label_create(card);
    // lv_obj_set_flex_grow(file_list, 1);
    // lv_obj_set_height(file_list, lv_pct(100));
    lv_obj_center(lbl_no_data);
    lv_obj_set_style_pad_all(lbl_no_data, 10, LV_PART_MAIN);
    lv_obj_set_style_border_color(lbl_no_data, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(lbl_no_data, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl_no_data, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_bg_color(lbl_no_data, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl_no_data, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_label_set_text(lbl_no_data, "Please select a profile");
}

lv_obj_t *make_field(lv_obj_t *parent, char *lbl, char *str_value, double *num_value, char *unit)
{
    lv_obj_t *field = lv_obj_create(parent);
    lv_obj_set_layout(field, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(field, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_border_width(field, 0, LV_PART_MAIN);
    lv_obj_set_width(field, lv_pct(100));
    lv_obj_set_height(field, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(field, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(field, 0, LV_PART_MAIN);

    lv_obj_t *field_lbl = lv_label_create(field);

    lv_obj_set_style_pad_all(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_border_color(field_lbl, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(field_lbl, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(field_lbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_color(field_lbl, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_text_color(field_lbl, lv_color_hex(CLR_TEXT_DIM), LV_PART_MAIN);
    lv_label_set_text(field_lbl, lbl);

    lv_obj_t *value_widget = lv_obj_create(field);
    lv_obj_set_layout(value_widget, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(value_widget, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(value_widget, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_ALIGN_CENTER);
    lv_obj_set_style_border_color(value_widget, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(value_widget, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(value_widget, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(value_widget, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(value_widget, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(value_widget, 5, LV_PART_MAIN);
    lv_obj_set_style_margin_right(value_widget, 10, LV_PART_MAIN);
    lv_obj_set_width(value_widget, lv_pct(100));
    lv_obj_set_height(value_widget, LV_SIZE_CONTENT);

    lv_obj_t *minus = lv_label_create(value_widget);
    lv_obj_set_style_border_color(minus, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(minus, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(minus, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(minus, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(minus, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_margin_right(minus, 5, LV_PART_MAIN);
    lv_obj_set_style_margin_left(minus, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(minus, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(minus, 5, LV_PART_MAIN);
    lv_obj_set_style_text_color(minus, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_label_set_text(minus, LV_SYMBOL_MINUS);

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

    lv_obj_t *plus = lv_label_create(value_widget);
    lv_obj_set_style_border_color(plus, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_style_border_width(plus, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(plus, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(plus, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(plus, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
    lv_obj_set_style_text_color(plus, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_pad_ver(plus, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(plus, 5, LV_PART_MAIN);
    // lv_obj_set_style_margin_left(plus, 5, LV_PART_MAIN);
    lv_label_set_text(plus, LV_SYMBOL_PLUS);

    char buf[32];
    if (num_value)
    {
        snprintf(buf, sizeof(buf), "%.1f", *num_value);
        lv_label_set_text_fmt(field_value, "%s%s", buf, unit != NULL ? unit : "");
        goto finally;
    }
    if (str_value)
    {
        lv_label_set_text_fmt(field_value, "%s%s", str_value, unit != NULL ? unit : "");
        goto finally;
    }

finally:
    return field;
}

void display_active_profile(profile_content_t *pc)
{
    lv_obj_delete(pane_brew);
    make_pane_brew();
    if (pc == NULL)
    {
        display_select_profile();
        return;
    }
    lv_obj_t *card = lv_obj_create(pane_brew);
    lv_obj_set_layout(card, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_width(card, lv_pct(30));
    lv_obj_set_height(card, lv_pct(100));
    lv_obj_set_style_pad_all(card, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(card, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_border_width(card, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_margin_top(pane_profile_buttons, 5, LV_PART_MAIN);
    // lv_obj_set_flex_grow(file_list, 1);
    // lv_obj_set_height(file_list, lv_pct(100));
    double temp = 87.0;
    make_field(card, "Target Weight", NULL, &pc->target_weight, "g");
    make_field(card, "Brew Temp", NULL, &temp, "C");
    make_field(card, "Steam", "57", NULL, "s");
    make_field(card, "Flush", "4", NULL, "s");
    make_field(card, "Hot Water", "60", NULL, "C");
}