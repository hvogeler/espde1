#include "brew_screen.h"
#include "../de1/profile.h"
#include "../de1/profile_content.h"
#include "../de1/de1_machine.h"
#include "../util.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "ui/fonts/roboto_bold_40.h"
#include "ui/fonts/roboto_bold_60.h"
#include "ui/fonts/roboto_regular_16.h"
#include "ui/components/header.h"
#include "ui/components/field.h"
#include "esp_heap_trace.h"
#include "colors.h"
#include "cJSON.h"
#include "../de1/ble.h"
#include "../de1/de1_state.h"
#include "../de1/de1_machine.h"

static const char *TAG = "brew_screen";

#define MAX_FILE_NAMES 256
#define PROFILE_IDX_PROP ()

static char *TITLE = "Brew";
static lv_obj_t *pane_main, *pane_profile_buttons;
static lv_obj_t *pane_brew = NULL;
static lv_obj_t *pane_de1_state = NULL;
static lv_obj_t *pane_profile = NULL;
static lv_obj_t *profile_btns[10];
static int last_profile_btns_idx = -1;

static void make_pane_brew();
static void make_state_pane();
static void make_profile_pane();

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

static void make_state_pane()
{
    pane_de1_state = lv_obj_create(pane_brew);
    lv_obj_set_style_flex_grow(pane_de1_state, 1, LV_PART_MAIN);
    lv_obj_set_height(pane_de1_state, lv_pct(30));
    lv_obj_set_style_bg_color(pane_de1_state, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_all(pane_de1_state, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_de1_state, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_de1_state, 0, 0);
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
    lv_obj_set_style_radius(pane_main, 0, 0);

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
    // lv_obj_set_style_margin_bottom(pane_profile_buttons, 0, LV_PART_MAIN);

    // lv_obj_set_style_margin_bottom(pane_profile_buttons, 5, LV_PART_MAIN);

    // lv_obj_set_style_border_width(pane_profile_buttons, CLR_SEPERATOR_WIDTH, LV_PART_MAIN);
    // lv_obj_set_style_border_side(pane_profile_buttons, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    // lv_obj_set_style_border_color(pane_profile_buttons, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    make_pane_brew();
    make_profile_pane();
    make_state_pane();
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

        if (de1_lock(1000))
        {
            de1_set_state(DE1_STATE_IDLE);
            de1_unlock();
        }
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

// static void display_select_profile()
// {
//     lv_obj_t *card = lv_obj_create(pane_brew);
//     lv_obj_set_layout(card, LV_LAYOUT_FLEX);
//     lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
//     lv_obj_set_width(card, LV_SIZE_CONTENT);
//     lv_obj_center(card);
//     lv_obj_set_style_bg_color(card, lv_color_hex(CLR_DARK_BG), LV_PART_MAIN);
//     lv_obj_set_style_border_width(card, 0, LV_PART_MAIN);
//     lv_obj_t *lbl_no_data = lv_label_create(card);
//     // lv_obj_set_flex_grow(file_list, 1);
//     // lv_obj_set_height(file_list, lv_pct(100));
//     lv_obj_center(lbl_no_data);
//     lv_obj_set_style_pad_all(lbl_no_data, 10, LV_PART_MAIN);
//     lv_obj_set_style_border_color(lbl_no_data, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
//     lv_obj_set_style_border_width(lbl_no_data, 0, LV_PART_MAIN);
//     lv_obj_set_style_text_font(lbl_no_data, &lv_font_montserrat_20, LV_PART_MAIN);
//     lv_obj_set_style_bg_color(lbl_no_data, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
//     lv_obj_set_style_text_color(lbl_no_data, lv_color_hex(CLR_TEXT_FG), LV_PART_MAIN);
//     lv_label_set_text(lbl_no_data, "Please select a profile");
// }

void field_btn_cb(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);
    int id = (int)(intptr_t)lv_obj_get_user_data(btn);
    ESP_LOGI(TAG, "Button Pressed: %d", id);
    if (profiles_lock(1000))
    {
        profile_content_t *pc = profiles_get_active_profile_content();
        profile_t *active_profile = profiles_get_active_profile();
        switch (id)
        {
        case FIELD_TGT_WEIGHT_MINUS:
            pc->target_weight--;
            break;
        case FIELD_TGT_WEIGHT_PLUS:
            pc->target_weight++;
            break;
        case FIELD_BREW_TEMP_MINUS:
            pc_adjust_brew_temp(pc, -1);
            break;
        case FIELD_BREW_TEMP_PLUS:
            pc_adjust_brew_temp(pc, 1);
            break;
        case FIELD_STEAM_MINUS:
            if (de1_lock(1000))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_steam_temp(de1->steam_temp - 1);
                de1_unlock();
            }
            break;
        case FIELD_STEAM_PLUS:
            if (de1_lock(1000))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_steam_temp(de1->steam_temp + 1);
                de1_unlock();
            }
            break;
        case FIELD_FLUSH_MINUS:
            if (de1_lock(1000))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_flush_seconds(de1->flush_seconds - 1);
                de1_unlock();
            }
            break;
        case FIELD_FLUSH_PLUS:
            if (de1_lock(1000))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_flush_seconds(de1->flush_seconds + 1);
                de1_unlock();
            }
            break;
        case FIELD_HOT_WATER_MINUS:
            if (de1_lock(1000))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_hot_water_temp(de1->hot_water_temp - 1);
                de1_unlock();
            }
            break;
        case FIELD_HOT_WATER_PLUS:
            if (de1_lock(1000))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_hot_water_temp(de1->hot_water_temp + 1);
                de1_unlock();
            }
            break;
        }

        cJSON *pc_json = pc_from_pc(pc);
        char *tmp = cJSON_Print(pc_json);
        heap_caps_free(active_profile->content);
        active_profile->content = heap_caps_calloc(strlen(tmp) + 1, sizeof(char), MALLOC_CAP_SPIRAM);
        strcpy(active_profile->content, tmp);
        ESP_LOGI(TAG, "Active Profile Content: \n%s", active_profile->content);
        free(tmp);
        cJSON_Delete(pc_json);

        display_active_profile(profiles_get_active_profile_content());
        profiles_unlock();
    }
}

lv_obj_t *tgt_weight_value = NULL;
lv_obj_t *brew_temp_value = NULL;
lv_obj_t *steam_value = NULL;
lv_obj_t *hot_water_temp = NULL;
lv_obj_t *flush_seconds = NULL;

static void make_profile_pane()
{
    if (pane_profile)
    {
        lv_obj_delete(pane_profile);
        pane_profile = NULL;
    }
    pane_profile = lv_obj_create(pane_brew);
    lv_obj_set_layout(pane_profile, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(pane_profile, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_profile, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_width(pane_profile, lv_pct(30));
    lv_obj_set_height(pane_profile, lv_pct(100));
    lv_obj_set_style_pad_all(pane_profile, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_left(pane_profile, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_top(pane_profile, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_profile, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_profile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    // lv_obj_set_style_margin_top(pane_profile, 15, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_profile, 0, 0);
    // lv_obj_set_flex_grow(file_list, 1);
    // lv_obj_set_height(file_list, lv_pct(100));

    double n = 0;

    field_config_t fc_tgt_weight = {
        .id_minus = FIELD_TGT_WEIGHT_MINUS,
        .id_plus = FIELD_TGT_WEIGHT_PLUS,
        .lbl = "Target Weight",
        .str_value = NULL,
        .num_value = &n,
        .unit = " g",
        .field_btn_cb = field_btn_cb,
    };
    tgt_weight_value = field_create(pane_profile, &fc_tgt_weight);

    field_config_t fc_brew_temp = {
        .id_minus = FIELD_BREW_TEMP_MINUS,
        .id_plus = FIELD_BREW_TEMP_PLUS,
        .lbl = "Brew Temp",
        .str_value = NULL,
        .num_value = &n,
        .unit = " C",
        .field_btn_cb = field_btn_cb,
    };
    brew_temp_value = field_create(pane_profile, &fc_brew_temp);

    if (de1_lock(1000))
    {
        // TODO: show steam water instead of steam duration
        de1_machine_t *de1 = de1_get_machine();
        field_config_t fc_steam = {
            .id_minus = FIELD_STEAM_MINUS,
            .id_plus = FIELD_STEAM_PLUS,
            .lbl = "Steam",
            .str_value = NULL,
            .num_value = &n,
            .unit = " s",
            .field_btn_cb = field_btn_cb,
        };
        steam_value = field_create(pane_profile, &fc_steam);

        field_config_t fc_flush = {
            .id_minus = FIELD_FLUSH_MINUS,
            .id_plus = FIELD_FLUSH_PLUS,
            .lbl = "Flush",
            .str_value = NULL,
            .num_value = &n,
            .unit = " s",
            .field_btn_cb = field_btn_cb,
        };
        flush_seconds = field_create(pane_profile, &fc_flush);

        field_config_t fc_hot_water = {
            .id_minus = FIELD_HOT_WATER_MINUS,
            .id_plus = FIELD_HOT_WATER_PLUS,
            .lbl = "Hot Water",
            .str_value = NULL,
            .num_value = &n,
            .unit = " C",
            .field_btn_cb = field_btn_cb,
        };
        hot_water_temp = field_create(pane_profile, &fc_hot_water);
        de1_unlock();
    }
}

void display_active_profile(profile_content_t *pc)
{
    if (pc)
    {
        if (tgt_weight_value)
        {
            field_set_field_value(tgt_weight_value, NULL, &pc->target_weight, " g");
        }
        if (brew_temp_value)
        {
            double temp = pc_get_brew_temp(pc);
            field_set_field_value(brew_temp_value, NULL, &temp, " C");
        }
        if (de1_lock(1000))
        {
            // TODO: show steam water instead of steam duration
            de1_machine_t *de1 = de1_get_machine();
            if (steam_value)
            {
                field_set_field_value(steam_value, NULL, &de1->steam_temp, " C");
            }
            if (flush_seconds)
            {
                field_set_field_value(flush_seconds, NULL, &de1->flush_seconds, " s");
            }
            if (hot_water_temp)
            {
                field_set_field_value(hot_water_temp, NULL, &de1->hot_water_temp, " C");
            }
            de1_unlock();
        }
    }
    // lv_obj_delete(pane_brew);
    // make_pane_brew();
    // if (pc == NULL)
    // {
    //     // display_select_profile();
    //     return;
    // }
    // if (pane_profile)
    // {
    //     lv_obj_delete(pane_profile);
    //     pane_profile = NULL;
    // }
    // pane_profile = lv_obj_create(pane_brew);
    // lv_obj_set_layout(pane_profile, LV_LAYOUT_FLEX);
    // lv_obj_set_flex_flow(pane_profile, LV_FLEX_FLOW_COLUMN);
    // lv_obj_set_flex_align(pane_profile, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    // lv_obj_set_width(pane_profile, lv_pct(30));
    // lv_obj_set_height(pane_profile, lv_pct(100));
    // lv_obj_set_style_pad_all(pane_profile, 0, LV_PART_MAIN);
    // lv_obj_set_style_pad_left(pane_profile, 10, LV_PART_MAIN);
    // lv_obj_set_style_pad_top(pane_profile, 10, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(pane_profile, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    // lv_obj_set_style_border_width(pane_profile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    // // lv_obj_set_style_margin_top(pane_profile, 15, LV_PART_MAIN);
    // lv_obj_set_style_radius(pane_profile, 0, 0);
    // // lv_obj_set_flex_grow(file_list, 1);
    // // lv_obj_set_height(file_list, lv_pct(100));

    // if (pc)
    // {
    //     field_config_t fc_tgt_weight = {
    //         .id_minus = FIELD_TGT_WEIGHT_MINUS,
    //         .id_plus = FIELD_TGT_WEIGHT_PLUS,
    //         .lbl = "Target Weight",
    //         .str_value = NULL,
    //         .num_value = &pc->target_weight,
    //         .unit = " g",
    //         .field_btn_cb = field_btn_cb,
    //     };
    //     field_create(pane_profile, &fc_tgt_weight);

    //     double temp = pc_get_brew_temp(pc);
    //     field_config_t fc_brew_temp = {
    //         .id_minus = FIELD_BREW_TEMP_MINUS,
    //         .id_plus = FIELD_BREW_TEMP_PLUS,
    //         .lbl = "Brew Temp",
    //         .str_value = NULL,
    //         .num_value = &temp,
    //         .unit = " C",
    //         .field_btn_cb = field_btn_cb,
    //     };
    //     field_create(pane_profile, &fc_brew_temp);

    //     if (de1_lock(1000))
    //     {
    //         // TODO: show steam water instead of steam duration
    //         de1_machine_t *de1 = de1_get_machine();
    //         field_config_t fc_steam = {
    //             .id_minus = FIELD_STEAM_MINUS,
    //             .id_plus = FIELD_STEAM_PLUS,
    //             .lbl = "Steam",
    //             .str_value = NULL,
    //             .num_value = &de1->steam_temp,
    //             .unit = " s",
    //             .field_btn_cb = field_btn_cb,
    //         };
    //         field_create(pane_profile, &fc_steam);

    //         field_config_t fc_flush = {
    //             .id_minus = FIELD_FLUSH_MINUS,
    //             .id_plus = FIELD_FLUSH_PLUS,
    //             .lbl = "Flush",
    //             .str_value = NULL,
    //             .num_value = &de1->flush_seconds,
    //             .unit = " s",
    //             .field_btn_cb = field_btn_cb,
    //         };
    //         field_create(pane_profile, &fc_flush);

    //         field_config_t fc_hot_water = {
    //             .id_minus = FIELD_HOT_WATER_MINUS,
    //             .id_plus = FIELD_HOT_WATER_PLUS,
    //             .lbl = "Hot Water",
    //             .str_value = NULL,
    //             .num_value = &de1->hot_water_temp,
    //             .unit = " C",
    //             .field_btn_cb = field_btn_cb,
    //         };
    //         field_create(pane_profile, &fc_hot_water);
    //         de1_unlock();
    //     }
    // }
}