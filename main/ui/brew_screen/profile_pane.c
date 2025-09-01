#include "profile_pane.h"
#include "esp_log.h"
#include "../../de1/profile.h"
#include "../../de1/profile_content.h"
#include "../../de1/de1_machine.h"
#include "../components/editable_field.h"
#include "../colors.h"

static const char *TAG = "profile_pane";
extern lv_obj_t *pane_profile;

static lv_obj_t *tgt_weight_value = NULL;
static lv_obj_t *brew_temp_value = NULL;
static lv_obj_t *steam_flow_value = NULL;
static lv_obj_t *hot_water_temp = NULL;
static lv_obj_t *flush_seconds = NULL;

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
        active_profile->content = heap_caps_calloc(strlen(tmp) + 1, sizeof(char), MALLOC_CAP_SPIRAM);
        strcpy(active_profile->content, tmp);
        ESP_LOGI(TAG, "Active Profile Content: \n%s", active_profile->content);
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
            field_set_field_value(tgt_weight_value, NULL, &pc->target_weight, " g");
        }
        if (brew_temp_value)
        {
            double temp = pc_get_brew_temp(pc);
            field_set_field_value(brew_temp_value, NULL, &temp, " C");
        }
        if (de1_machine_lock(1000, "profile_pane-7"))
        {
            de1_machine_t *de1 = de1_get_machine();
            if (steam_flow_value)
            {
                field_set_field_value(steam_flow_value, NULL, &de1->steam_flow, " ");
            }
            if (flush_seconds)
            {
                field_set_field_value(flush_seconds, NULL, &de1->flush_seconds, " s");
            }
            if (hot_water_temp)
            {
                field_set_field_value(hot_water_temp, NULL, &de1->hot_water_temp, " C");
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
        .unit = " C",
        .field_btn_cb = field_btn_cb,
    };
    brew_temp_value = editable_field_create(pane_profile, &fc_brew_temp);

    if (de1_machine_lock(1000, "profile_pane-8"))
    {
        de1_machine_t *de1 = de1_get_machine();
        field_config_t fc_steam = {
            .id_minus = FIELD_STEAM_MINUS,
            .id_plus = FIELD_STEAM_PLUS,
            .lbl = "Steam Flow",
            .str_value = NULL,
            .num_value = &n,
            .unit = " ",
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
        de1_machine_unlock();
    }
}
