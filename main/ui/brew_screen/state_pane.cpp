#include "state_pane.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include <math.h>

extern "C" {
#include "../../de1/machine/de1_machine.h"
#include "../components/view_field.h"
#include "../../de1/shot/de1_shot_settings.h"
#include "../colors.h"
#include "../../decent_scale/decent_scale_ble.h"
#include "../../decent_scale/scale.h"
}

#define FIELD_WITH (35)

static const char *TAG = "profile_pane";
static lv_obj_t *pane_state = NULL;

// static lv_obj_t *de1_state_value = NULL;
// static lv_obj_t *de1_temp_head_value = NULL;

// static int32_t column_dsc[] = {100, 80, 100, 80, 100, 80, LV_GRID_TEMPLATE_LAST}; /* 2 columns with 100- and 400-px width */
// static int32_t row_dsc[] = {15, 15, 15, LV_GRID_TEMPLATE_LAST};                   /* 3 100-px tall rows */

// static view_field_config_t cfg_state = {
//     .lbl = "",
//     .str_value = "--",
//     .num_value = NULL,
//     .col = 0,
//     .row = 0,
//     .width_in_pixel = FIELD_WITH,
// };

static view_field_config_t cfg_group = {
    .lbl = "Group",
    .str_value = "--",
    .num_value = NULL,
    .unit = "°",
    .col = 0,
    .row = 1,
    .width_in_pixel = FIELD_WITH,
};

static view_field_config_t cfg_mix = {
    .lbl = "Mix",
    .str_value = "--",
    .num_value = NULL,
    .unit = "°",
    .col = 0,
    .row = 1,
    .width_in_pixel = FIELD_WITH,
};

static view_field_config_t cfg_flow = {
    .lbl = "Flow",
    .str_value = "--",
    .num_value = NULL,
    // .unit = "mL/s",
    .col = 2,
    .row = 0,
    .width_in_pixel = FIELD_WITH,
};

static view_field_config_t cfg_pressure = {
    .lbl = "Pressure",
    .str_value = "--",
    .num_value = NULL,
    // .unit = "bar",
    .col = 2,
    .row = 0,
    .width_in_pixel = FIELD_WITH,
};

static view_field_config_t cfg_weight = {
    .lbl = "Weight",
    .str_value = "--",
    .num_value = NULL,
    .unit = "g",
    .col = 2,
    .row = 0,
    .width_in_pixel = FIELD_WITH,
};

// TODO: Tare the scale when Weight label is pressed
// TODO: If scale is not connected, connect to it and tare
static view_field_config_t cfg_timer = {
    .lbl = "Time",
    .str_value = "--",
    .num_value = NULL,
    .unit = "s",
    .col = 2,
    .row = 0,
    .width_in_pixel = FIELD_WITH,
};

// void sp_set_state_value(char *v)
// {
//     view_field_set_value(cfg_state.value_child, v, NULL, NULL);
// }

void sp_set_group_value(double v)
{
    view_field_set_value(cfg_group.value_child, NULL, &v, "°", "%.0f");
}

void sp_set_mix_value(double v)
{
    view_field_set_value(cfg_mix.value_child, NULL, &v, "°", "%.0f");
}

void sp_set_flow_value(double v)
{
    view_field_set_value(cfg_flow.value_child, NULL, &v, NULL, NULL);
}

void sp_set_pressure_value(double v)
{
    view_field_set_value(cfg_pressure.value_child, NULL, &v, NULL, NULL);
}

void sp_set_weight_value(double v)
{
    view_field_set_value(cfg_weight.value_child, NULL, &v, "g", "%.0f");
}

void sp_set_timer_value(double v)
{
    double tmp = round(v);
    view_field_set_value(cfg_timer.value_child, NULL, &tmp, "s", "%2.0f");
}

void sp_click_state_cb(lv_event_t *e)
{
    ESP_LOGI(TAG, "state pressed");
    if (de1_machine_lock(1000, "state_pane-1"))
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
            de1_machine_unlock();
            de1_set_state(DE1_STATE_SLEEP);
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

static void connect_scale_cb(lv_event_t *e)
{
    ESP_LOGI(TAG, "Weight pressed - attempting to reconnect to scale");
    if (cfg_weight.value_child)
    {
        lv_label_set_text(cfg_weight.value_child, "...");
        if (scale_lock(1000, "state_pane-2"))
        {
            if (!scale_get_is_ble_connected())
            {
                scale_unlock();
                esp_err_t ret = ble_ds_reconnect();
                if (ret != ESP_OK)
                {
                    ESP_LOGW(TAG, "Scale reconnect failed, falling back to scan: %s", esp_err_to_name(ret));
                    start_scan();
                }
            }
            else
            {
                scale_unlock();
            }
        }
    }
}

void sp_make_state_pane(lv_obj_t *parent)
{
    pane_state = lv_obj_create(parent);
    lv_obj_set_scrollbar_mode(pane_state, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_flow(pane_state, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(pane_state, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    // lv_obj_set_style_flex_grow(pane_state, 1, LV_PART_MAIN);
    lv_obj_set_width(pane_state, LV_PCT(100));
    // lv_obj_set_grid_dsc_array(pane_state, column_dsc, row_dsc);

    lv_obj_set_height(pane_state, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(pane_state, lv_color_hex(CLR_DEFAULT_BG), LV_PART_MAIN);
    lv_obj_set_style_pad_hor(pane_state, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(pane_state, 5, LV_PART_MAIN);
    lv_obj_set_style_border_width(pane_state, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(pane_state, 0, 0);

    view_field_create(pane_state, &cfg_mix);
    view_field_set_value(cfg_mix.value_child, cfg_mix.str_value, cfg_mix.num_value, cfg_mix.unit, "%.0f");

    view_field_create(pane_state, &cfg_group);
    view_field_set_value(cfg_group.value_child, cfg_group.str_value, cfg_group.num_value, cfg_group.unit, "%.0f");

    view_field_create(pane_state, &cfg_flow);
    view_field_set_value(cfg_flow.value_child, cfg_flow.str_value, cfg_flow.num_value, cfg_flow.unit, "%.0f");

    view_field_create(pane_state, &cfg_pressure);
    view_field_set_value(cfg_pressure.value_child, cfg_pressure.str_value, cfg_pressure.num_value, cfg_pressure.unit, "%.0f");

    view_field_create(pane_state, &cfg_weight);
    view_field_set_value(cfg_weight.value_child, cfg_weight.str_value, cfg_weight.num_value, cfg_weight.unit, "%.0f");
    lv_obj_add_event_cb(cfg_weight.value_child, connect_scale_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(cfg_weight.value_child, LV_OBJ_FLAG_CLICKABLE);

    view_field_create(pane_state, &cfg_timer);
    view_field_set_value(cfg_timer.value_child, cfg_timer.str_value, cfg_timer.num_value, cfg_timer.unit, "%.0f");

    // view_field_create(pane_state, &cfg_state);
    // view_field_set_value(cfg_state.value_child, cfg_state.str_value, cfg_state.num_value, cfg_state.unit);
    // lv_obj_add_event_cb(cfg_state.value_child, sp_click_state_cb, LV_EVENT_CLICKED, NULL);
    // lv_obj_add_flag(cfg_state.value_child, LV_OBJ_FLAG_CLICKABLE);
}
