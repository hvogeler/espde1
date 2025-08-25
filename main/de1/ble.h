#pragma once
#include <stdbool.h>
#include "esp_gattc_api.h"
#define PROFILE_A_APP_ID 0

#define DE1_CHARAC_STATE 0xA002
#define DE1_CHARAC_SHOT 0xA00D
#define DE1_CHARAC_SHOT_FRAME 0xA010
#define DE1_CHARAC_SHOT_DESC 0xA00F
#define DE1_CHARAC_SHOT_SETTINGS 0xA00B
#define DE1_CHARAC_STATE_INFO 0xA00E

enum unit_t
{
    GRAM,
    OUNCE,
};

struct gattc_profile_inst
{
    esp_gattc_cb_t gattc_cb;
    uint16_t gattc_if;
    uint16_t app_id;
    uint16_t conn_id;
    uint16_t service_start_handle;
    uint16_t service_end_handle;
    uint16_t state_char_handle;
    uint16_t state_info_char_handle;
    uint16_t shot_char_handle;
    uint16_t shot_settings_char_handle;
    uint16_t shot_frame_char_handle;
    uint16_t shot_desc_char_handle;
    esp_bd_addr_t remote_bda;
};

typedef struct __attribute__((packed))
{
    uint16_t timer;
    uint16_t group_pressure;
    uint16_t group_flow;
    uint16_t mix_temp;
    uint8_t head_temp_1;
    uint8_t head_temp_2;
    uint8_t head_temp_3;
    uint16_t set_mix_temp;
    uint16_t set_head_temp;
    uint8_t set_group_pressure;
    uint8_t set_group_flow;
    uint8_t frame_number;
    uint8_t steam_temp;
} shot_t;

void de1_connect(void);
void de1_disconnect(void);

// void scale_tare();
// void scale_led_on_gram();
// void scale_led_on_ounce();
// void scale_led_off();
// void scale_power_off();
// void scale_timer_on();
// void scale_timer_off();
// void scale_timer_reset();
// int16_t get_weight10();
// void set_unit(enum unit_t unit);

void de1_set_connected(bool isConnected);
bool de1_is_connected(void);
void de1_sleep();
// bool de1_lock(int timeout_ms);
// void de1_unlock();
void de1_ble_write_char(uint8_t write_data[], int len, uint16_t char_handle);
