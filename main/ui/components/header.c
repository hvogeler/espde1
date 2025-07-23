#include "header.h"
#include <string.h>
#include "esp_log.h"
#include "ui/fonts/roboto_regular_16.h"
#include "ui/fonts/roboto_regular_20.h"
#include "ui/fonts/roboto_bold_40.h"
#include "../navi.h"
#include "../colors.h"
#include "../../de1/ble.h"
#include "../../de1/de1_state.h"
#include "../../de1/de1_machine.h"
#include "freertos/FreeRTOS.h"

static char *TAG = "header";

static char current_title[64] = {0};
static lv_obj_t *pane_header, *lbl_title, *lbl_back, *lbl_next;

// static void swipe_event_handler(lv_event_t *e)
// {
//     lv_event_code_t code = lv_event_get_code(e);
//     lv_obj_t *obj = lv_event_get_target(e);

//     if (code == LV_EVENT_GESTURE)
//     {
//         lv_dir_t gesture_dir = lv_indev_get_gesture_dir(lv_indev_get_act());

//         switch (gesture_dir)
//         {
//         case LV_DIR_LEFT:
//             ESP_LOGI(TAG, "Swipe LEFT detected");
//             navi_previous_screen();
//             break;

//         case LV_DIR_RIGHT:
//             ESP_LOGI(TAG, "Swipe RIGHT detected");
//             navi_next_screen();
//             break;

//         case LV_DIR_TOP:
//             ESP_LOGI(TAG, "Swipe UP detected");
//             break;

//         case LV_DIR_BOTTOM:
//             ESP_LOGI(TAG, "Swipe DOWN detected");
//             break;

//         default:
//             break;
//         }
//     }
// }

void click_title_handler(lv_event_t *e)
{
    if (de1_lock(1000))
    {
        if (!de1_is_connected())
        {
            de1_connect();
        }
        else
        {
            de1_set_state(DE1_STATE_SLEEP);
            vTaskDelay(pdMS_TO_TICKS(1000));
            de1_disconnect();
        }
        de1_unlock();
    }
}

void header_set_connected(bool)
{
    char title_connected[64] = {0};
    if (de1_is_connected())
    {
        lv_snprintf(title_connected, 64, "%s - %s", current_title, "Connected");
    }
    else
    {
        lv_snprintf(title_connected, 64, "%s - %s", current_title, "Not Connected");
    }
    lv_label_set_text(lbl_title, title_connected);
}

lv_obj_t *header_create(lv_obj_t *screen, const char *title)
{
    if (strlen(title) < 50)
    {
        strcpy(current_title, title);
    }
    else
    {
        strcpy(current_title, "title too long");
    }

    pane_header = lv_obj_create(screen);
    lv_obj_set_height(pane_header, LV_SIZE_CONTENT);
    lv_obj_set_width(pane_header, lv_pct(100));
    lv_obj_set_style_pad_hor(pane_header, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(pane_header, 5, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_header, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_header, CLR_SEPERATOR_WIDTH, LV_PART_MAIN);
    lv_obj_set_style_border_side(pane_header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(pane_header, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_layout(pane_header, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(pane_header, LV_FLEX_FLOW_ROW);

    // lv_obj_clear_flag(pane_header, LV_OBJ_FLAG_SCROLLABLE);
    // lv_obj_add_flag(pane_header, LV_OBJ_FLAG_CLICKABLE);
    // lv_obj_add_flag(pane_header, LV_OBJ_FLAG_GESTURE_BUBBLE);
    // lv_obj_add_event_cb(pane_header, swipe_event_handler, LV_EVENT_ALL, NULL);

    lv_obj_set_flex_align(pane_header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // btn_back = lv_button_create(pane_header);
    // lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x000000), LV_PART_MAIN);
    // lv_obj_set_style_text_font(btn_back, &roboto_regular_16, LV_PART_MAIN);
    lbl_back = lv_label_create(pane_header);
    lv_obj_add_event_cb(lbl_back, navi_previous_screen, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(lbl_back, LV_OBJ_FLAG_CLICKABLE);
    lv_label_set_text(lbl_back, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(lbl_back, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_obj_set_style_pad_ver(lbl_back, 5, LV_PART_MAIN);
    // lv_obj_set_height(lbl_back, lv_pct(100));
    lv_obj_set_style_pad_right(lbl_back, 100, LV_PART_MAIN);
    // lv_obj_set_style_border_width(lbl_back, 1, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(lbl_back, lv_color_hex(0x555555), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl_back, &lv_font_montserrat_14, LV_PART_MAIN);

    char title_connected[64] = {0};
    if (de1_is_connected())
    {
        lv_snprintf(title_connected, 64, "%s - %s", title, "Connected");
    }
    else
    {
        lv_snprintf(title_connected, 64, "%s - %s", title, "Not Connected");
    }

    lbl_title = lv_label_create(pane_header);
    lv_obj_set_style_text_color(lbl_title, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_label_set_text(lbl_title, title_connected);
    lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_add_flag(lbl_title, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(lbl_title, click_title_handler, LV_EVENT_CLICKED, NULL);

    // btn_next = lv_btn_create(pane_header);

    // lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x000000), LV_PART_MAIN);
    lbl_next = lv_label_create(pane_header);
    lv_obj_add_flag(lbl_next, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(lbl_next, navi_next_screen, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_text_color(lbl_next, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
    lv_label_set_text(lbl_next, LV_SYMBOL_RIGHT);
    lv_obj_set_style_pad_ver(lbl_next, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_left(lbl_next, 100, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(lbl_next, lv_color_hex(0x555555), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl_next, &lv_font_montserrat_14, LV_PART_MAIN);

    // lv_obj_set_style_pad_all(lbl_title, 0, LV_PART_MAIN);
    // lv_obj_set_style_margin_all(lbl_title, 1, LV_PART_MAIN);
    // lv_obj_set_style_text_font(lbl_title, &roboto_regular_16, LV_PART_MAIN);

    return pane_header;
}