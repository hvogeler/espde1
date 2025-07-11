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
static lv_obj_t *lbl_dummy, *pane_main;
// static lv_obj_t *file_btns[MAX_FILE_NAMES];
// static char *filenames[MAX_FILE_NAMES];
// static int file_btns_idx = 0;

void make_brew_screen(lv_obj_t *screen)
{
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_text_color(screen, lv_color_hex(0x00ffff), LV_PART_MAIN);

    // lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);

    lv_obj_t *header = header_create(screen, "Brew");
    // lv_obj_set_style_height(header, 20, LV_PART_MAIN);
    pane_main = lv_obj_create(screen);
    lv_obj_set_width(pane_main, lv_pct(100));
    lv_obj_set_style_bg_color(pane_main, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_layout(pane_main, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_grow(pane_main, 1, LV_PART_MAIN);
    lv_obj_set_flex_flow(pane_main, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_main, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_text_color(pane_main, lv_color_hex(0x00ffff), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_main, 0, LV_PART_MAIN);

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
