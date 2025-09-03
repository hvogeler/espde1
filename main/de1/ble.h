#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_gattc_api.h"
#define PROFILE_A_APP_ID 0

#define DE1_CHARAC_STATE 0xA002
#define DE1_CHARAC_SHOT_INFO 0xA00D
#define DE1_CHARAC_SHOT_FRAME 0xA010
#define DE1_CHARAC_SHOT_DESC 0xA00F
#define DE1_CHARAC_SHOT_SETTINGS 0xA00B
#define DE1_CHARAC_STATE_INFO 0xA00E

typedef struct
{
    uint16_t uuid;
    uint16_t handle;
    char *name;
} de1_charac_t;

static de1_charac_t de1_characs[] = {
    {0xa001, 0, "versions"},
    {DE1_CHARAC_STATE, 0, "state"},
    {0xa006, 0, "write_to_memory"},
    {0xa009, 0, "fw_map_request"},
    {DE1_CHARAC_SHOT_SETTINGS, 0, "shot_settings"},
    {DE1_CHARAC_SHOT_INFO, 0, "shot_info"},
    {DE1_CHARAC_STATE_INFO, 0, "state_info"},
    {DE1_CHARAC_SHOT_DESC, 0, "shot_descr"},
    {DE1_CHARAC_SHOT_FRAME, 0, "shot_frame"},
    {0xa011, 0, "water_level"},
    {0xa012, 0, "calibration"},
};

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
    // uint16_t state_char_handle;
    // uint16_t state_info_char_handle;
    // uint16_t shot_info_char_handle;
    // uint16_t shot_settings_char_handle;
    // uint16_t shot_frame_char_handle;
    // uint16_t shot_desc_char_handle;
    de1_charac_t *characs;
    esp_bd_addr_t remote_bda;
};

// Property bits fuer esp_gattc_char_elem_t.properties
// They define the charachteristic's properties
#define ESP_GATT_CHAR_PROP_BIT_BROADCAST (1 << 0) /* 0x01 - Broadcast */
#define ESP_GATT_CHAR_PROP_BIT_READ (1 << 1)      /* 0x02 - Read */
#define ESP_GATT_CHAR_PROP_BIT_WRITE_NR (1 << 2)  /* 0x04 - Write No Response */
#define ESP_GATT_CHAR_PROP_BIT_WRITE (1 << 3)     /* 0x08 - Write */
#define ESP_GATT_CHAR_PROP_BIT_NOTIFY (1 << 4)    /* 0x10 - Notify */
#define ESP_GATT_CHAR_PROP_BIT_INDICATE (1 << 5)  /* 0x20 - Indicate */
#define ESP_GATT_CHAR_PROP_BIT_AUTH (1 << 6)      /* 0x40 - Authenticated Signed Writes */
#define ESP_GATT_CHAR_PROP_BIT_EXT_PROP (1 << 7)  /* 0x80 - Extended Properties */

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
void de1_ble_write_char(uint8_t write_data[], int len, uint16_t char_handle);
void de1_ble_read_char(de1_charac_t *charac);
de1_charac_t *find_characteristic_by_uuid(uint16_t uuid);
de1_charac_t *find_characteristic_by_handle(uint16_t handle);