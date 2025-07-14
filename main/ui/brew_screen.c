#include "brew_screen.h"
#include "../de1/profile.h"
#include "../util.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "ui/fonts/roboto_bold_40.h"
#include "ui/fonts/roboto_bold_60.h"
#include "ui/fonts/roboto_regular_16.h"
#include "ui/components/header.h"

static const char *TAG = "brew_screen";

#define MAX_FILE_NAMES 256
#define PROFILE_IDX_PROP ()

static char *TITLE = "Brew";
static lv_obj_t *lbl_dummy;
static lv_obj_t *pane_main, *pane_profile_buttons;
static lv_obj_t *profile_btns[10];
static int last_profile_btns_idx = -1;

void make_brew_screen(lv_obj_t *screen)
{
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000033), LV_PART_MAIN);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(screen, lv_color_hex(0x00ffff), LV_PART_MAIN);

    // lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);

    header_create(screen, TITLE);
    // lv_obj_t *header = header_create(screen, TITLE);
    // lv_obj_set_style_height(header, 20, LV_PART_MAIN);

    pane_main = lv_obj_create(screen);
    lv_obj_set_width(pane_main, lv_pct(100));
    lv_obj_set_style_pad_ver(pane_main, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(pane_main, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_main, lv_color_hex(0x000033), LV_PART_MAIN);
    lv_obj_set_layout(pane_main, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_main, 1, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_main, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_main, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(pane_main, lv_color_hex(0x00ffff), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_main, 0, LV_PART_MAIN);

    pane_profile_buttons = lv_obj_create(pane_main);
    lv_obj_set_width(pane_profile_buttons, lv_pct(100));
    lv_obj_set_height(pane_profile_buttons, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(pane_profile_buttons, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_profile_buttons, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_layout(pane_profile_buttons, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_profile_buttons, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_profile_buttons, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(pane_profile_buttons, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_text_color(pane_profile_buttons, lv_color_hex(0x00ffff), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_profile_buttons, 0, LV_PART_MAIN);

    lbl_dummy = lv_label_create(pane_main);
    // lv_obj_set_flex_grow(file_list, 1);
    // lv_obj_set_height(file_list, lv_pct(100));
    // lv_obj_set_width(file_list, lv_pct(50));
    lv_obj_set_style_pad_all(lbl_dummy, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(lbl_dummy, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_color(lbl_dummy, lv_color_hex(0x008888), LV_PART_MAIN);
    lv_obj_set_style_border_width(lbl_dummy, 2, LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl_dummy, &roboto_bold_60, LV_PART_MAIN);
    lv_label_set_text(lbl_dummy, TITLE);
}

void make_profile_buttons(const int *profile_indexes, int len)
{
    if (profile_indexes == NULL)
    {
        return;
    }
    ESP_LOGI(TAG, "A");
    for (int i = 0; i <= last_profile_btns_idx; i++)
    {
        ESP_LOGI(TAG, "Delete button %d", i);
        lv_obj_delete(profile_btns[i]);
    }
    ESP_LOGI(TAG, "B");
    last_profile_btns_idx = -1;

    for (int i = 0; i < len; i++)
    {
        profile_t *prof = profiles_get_profile(profile_indexes[i]);
        if (prof != NULL)
        {
            ESP_LOGI(TAG, "%d", i);
            lv_obj_t *btn = lv_button_create(pane_profile_buttons);
            lv_obj_set_width(btn, lv_pct((100 / len) - 1));
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x777777), LV_PART_MAIN);
            lv_obj_t *lbl = lv_label_create(btn);
            lv_obj_set_width(lbl, lv_pct(95));
            lv_label_set_text(lbl, prof->name);
            lv_label_set_long_mode(lbl, LV_LABEL_LONG_MODE_WRAP);
            lv_obj_center(lbl);
            profile_btns[++last_profile_btns_idx] = btn;
        }
    }
}