#include "esp_log.h"
#include "../components/editable_field.h"
#include "../components/button_style.h"

extern "C"
{
#include "profile_pane.h"
#include "../../de1/profile/profile.h"
#include "../../de1/profile/profile_content.h"
#include "../../de1/machine/de1_machine.h"
#include "../../decent_scale/scale.h"
#include "../colors.h"
#include "../../de1/shot/de1_shot_settings.h"
}

static const char *TAG = "profile_pane";
extern lv_obj_t *pane_profile;

static lv_obj_t *tgt_weight_value = NULL;
static lv_obj_t *brew_temp_value = NULL;
static lv_obj_t *steam_flow_value = NULL;
static lv_obj_t *hot_water_temp = NULL;
static lv_obj_t *flush_seconds = NULL;
static lv_obj_t *lbl_state = NULL;

void pp_click_state_cb(lv_event_t *e);

void field_btn_cb(lv_event_t *e)
{
    lv_obj_t *btn = static_cast<lv_obj_t *>(lv_event_get_target(e));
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
            profiles_mark_active_profile_content_as_mutated();
            break;
        case FIELD_TGT_WEIGHT_PLUS:
            pc->target_weight++;
            profiles_mark_active_profile_content_as_mutated();
            break;
        case FIELD_BREW_TEMP_MINUS:
            pc_adjust_brew_temp(pc, -1);
            profiles_mark_active_profile_content_as_mutated();
            break;
        case FIELD_BREW_TEMP_PLUS:
            pc_adjust_brew_temp(pc, 1);
            profiles_mark_active_profile_content_as_mutated();
            break;
        case FIELD_STEAM_MINUS:
            if (de1_machine_lock(1000, "profile_pane-1"))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_steam_flow(de1->steam_flow - .1);
                de1_machine_unlock();
            }
            break;
        case FIELD_STEAM_PLUS:
            if (de1_machine_lock(1000, "profile_pane-2"))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_steam_flow(de1->steam_flow + .1);
                de1_machine_unlock();
            }
            break;
        case FIELD_FLUSH_MINUS:
            if (de1_machine_lock(1000, "profile_pane-3"))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_flush_seconds(de1->flush_seconds - 1);
                de1_machine_unlock();
            }
            break;
        case FIELD_FLUSH_PLUS:
            if (de1_machine_lock(1000, "profile_pane-4"))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_flush_seconds(de1->flush_seconds + 1);
                de1_machine_unlock();
            }
            break;
        case FIELD_HOT_WATER_MINUS:
            if (de1_machine_lock(1000, "profile_pane-5"))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_hot_water_temp(de1->hot_water_temp - 1);
                de1_machine_unlock();
            }
            break;
        case FIELD_HOT_WATER_PLUS:
            if (de1_machine_lock(1000, "profile_pane-6"))
            {
                de1_machine_t *de1 = de1_get_machine();
                de1_set_hot_water_temp(de1->hot_water_temp + 1);
                de1_machine_unlock();
            }
            break;
        }

        cJSON *pc_json = pc_from_pc(pc);
        char *tmp = cJSON_Print(pc_json);
        heap_caps_free(active_profile->content);
        active_profile->content = static_cast<char *>(heap_caps_calloc(strlen(tmp) + 1, sizeof(char), MALLOC_CAP_SPIRAM));
        strcpy(active_profile->content, tmp);
        // ESP_LOGI(TAG, "Active Profile Content: \n%s", active_profile->content);
        free(tmp);
        cJSON_Delete(pc_json);

        display_active_profile(profiles_get_active_profile_content());
        profiles_unlock();
    }
}

void display_active_profile(profile_content_t *pc)
{
    if (pc)
    {
        if (tgt_weight_value)
        {
            field_set_field_value(tgt_weight_value, NULL, &pc->target_weight, NULL, " g");
        }
        if (brew_temp_value)
        {
            double temp = pc_get_brew_temp(pc);
            field_set_field_value(brew_temp_value, NULL, &temp, NULL, " °C");
        }
        if (de1_machine_lock(1000, "profile_pane-7"))
        {
            de1_machine_t *de1 = de1_get_machine();
            if (steam_flow_value)
            {
                field_set_field_value(steam_flow_value, NULL, &de1->steam_flow, "%.1f", " ml/s");
            }
            if (flush_seconds)
            {
                field_set_field_value(flush_seconds, NULL, &de1->flush_seconds, NULL, " s");
            }
            if (hot_water_temp)
            {
                field_set_field_value(hot_water_temp, NULL, &de1->hot_water_temp, NULL, " C");
            }
            de1_machine_unlock();
        }
    }
}

void make_profile_pane(lv_obj_t *parent)
{
    if (pane_profile)
    {
        lv_obj_delete(pane_profile);
        pane_profile = NULL;
    }
    pane_profile = lv_obj_create(parent);
    lv_obj_set_layout(pane_profile, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(pane_profile, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pane_profile, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_width(pane_profile, lv_pct(20));
    lv_obj_set_height(pane_profile, lv_pct(100));
    lv_obj_set_style_pad_all(pane_profile, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_right(pane_profile, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_top(pane_profile, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(pane_profile, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    // lv_obj_set_style_border_width(pane_profile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(pane_profile, CLR_SEPERATOR_WIDTH, LV_PART_MAIN);
    lv_obj_set_style_border_side(pane_profile, LV_BORDER_SIDE_RIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_color(pane_profile, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(pane_profile, LV_SCROLLBAR_MODE_OFF);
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
    tgt_weight_value = editable_field_create(pane_profile, &fc_tgt_weight);

    field_config_t fc_brew_temp = {
        .id_minus = FIELD_BREW_TEMP_MINUS,
        .id_plus = FIELD_BREW_TEMP_PLUS,
        .lbl = "Brew Temp",
        .str_value = NULL,
        .num_value = &n,
        .unit = " °C",
        .field_btn_cb = field_btn_cb,
    };
    brew_temp_value = editable_field_create(pane_profile, &fc_brew_temp);

    if (de1_machine_lock(1000, "profile_pane-8"))
    {
        // de1_machine_t *de1 = de1_get_machine();
        field_config_t fc_steam = {
            .id_minus = FIELD_STEAM_MINUS,
            .id_plus = FIELD_STEAM_PLUS,
            .lbl = "Steam Flow",
            .str_value = NULL,
            .num_value = &n,
            .unit = " ml/s",
            .field_btn_cb = field_btn_cb,
        };
        steam_flow_value = editable_field_create(pane_profile, &fc_steam);

        field_config_t fc_flush = {
            .id_minus = FIELD_FLUSH_MINUS,
            .id_plus = FIELD_FLUSH_PLUS,
            .lbl = "Flush",
            .str_value = NULL,
            .num_value = &n,
            .unit = " s",
            .field_btn_cb = field_btn_cb,
        };
        flush_seconds = editable_field_create(pane_profile, &fc_flush);

        // field_config_t fc_hot_water = {
        //     .id_minus = FIELD_HOT_WATER_MINUS,
        //     .id_plus = FIELD_HOT_WATER_PLUS,
        //     .lbl = "Hot Water",
        //     .str_value = NULL,
        //     .num_value = &n,
        //     .unit = " C",
        //     .field_btn_cb = field_btn_cb,
        // };
        // hot_water_temp = editable_field_create(pane_profile, &fc_hot_water);

        // create state button
        lv_obj_t *btn_state = lv_button_create(pane_profile);
        static lv_style_t default_style, pressed_style;
        make_default_style(&default_style);
        make_pressed_style(&pressed_style);
        lv_obj_remove_style_all(btn_state);
        lv_obj_add_style(btn_state, &default_style, LV_STATE_DEFAULT);
        lv_obj_add_style(btn_state, &pressed_style, LV_STATE_PRESSED);

        // lv_obj_set_style_bg_color(btn_state, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
        // lv_obj_set_style_opa(btn_state, LV_OPA_100, LV_PART_MAIN);
        // lv_obj_set_style_bg_opa(state_pane, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_width(btn_state, lv_pct(100));
        lv_obj_add_event_cb(btn_state, pp_click_state_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(btn_state, LV_OBJ_FLAG_CLICKABLE);
        // lv_obj_set_style_border_width(btn_state, 2, LV_PART_MAIN);
        // lv_obj_set_style_radius(btn_state, 5, 0);
        // lv_obj_set_style_border_color(btn_state, lv_color_hex(CLR_SEPARATOR), LV_PART_MAIN);
        lv_obj_set_flex_grow(btn_state, 1); // Grow to fill remaining space

        lbl_state = lv_label_create(btn_state);
        lv_obj_set_style_text_color(lbl_state, lv_color_hex(CLR_STATE), LV_PART_MAIN);
        lv_obj_set_height(lbl_state, LV_SIZE_CONTENT);
        lv_obj_set_width(lbl_state, LV_SIZE_CONTENT);
        lv_obj_set_style_text_font(lbl_state, &lv_font_montserrat_20, LV_PART_MAIN);
        lv_obj_set_style_pad_all(lbl_state, 0, LV_PART_MAIN);
        // lv_obj_set_style_text_align(lbl_state, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN); // Horizontal centering
        lv_label_set_text(lbl_state, "--");
        lv_label_set_long_mode(lbl_state, LV_LABEL_LONG_CLIP);
        lv_obj_center(lbl_state);

        de1_machine_unlock();
    }
}

void pp_set_state_value(char *state)
{
    if (lbl_state && state)
    {
        lv_label_set_text_fmt(lbl_state, state);
    }
}

void pp_click_state_cb(lv_event_t *e)
{
    if (de1_machine_lock(1000, "profile_pane-9"))
    {
        de1_machine_t *de1 = de1_get_machine();
        if (de1->state == DE1_STATE_SLEEP)
        {
            de1_machine_unlock();
            de1_machine_get_ready();
            vTaskDelay(pdMS_TO_TICKS(1000));

            de1_read_shot_settings();

            de1_shot_settings_t shot_settings;
            de1_shot_settings_new(&shot_settings);
            de1_send_shot_settings(&shot_settings); // BLE 0xA00B

            de1_read_shot_settings();

            return;
        }
        else
        {
            de1_set_state(DE1_STATE_SLEEP);
            if (profiles_lock(1000))
            {
                profiles_save_active_profile();
                profiles_unlock();
            }
            de1_machine_unlock();
            if (scale_lock(1000, "profile_pane-10"))
            {
                if (scale_get_is_ble_connected())
                {
                    scale_power_off();
                }
                scale_unlock();
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}
