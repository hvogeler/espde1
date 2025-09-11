#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_gattc_api.h"
#define PROFILE_A_APP_ID 0

#define DE1_CHARAC_STATE 0xA002
#define DE1_CHARAC_MEMORY_READ 0xA005
#define DE1_CHARAC_MEMORY_WRITE 0xA006
#define DE1_CHARAC_SHOT_INFO 0xA00D
#define DE1_CHARAC_SHOT_FRAME 0xA010
#define DE1_CHARAC_SHOT_DESC 0xA00F
#define DE1_CHARAC_SHOT_SETTINGS 0xA00B
#define DE1_CHARAC_STATE_INFO 0xA00E
#define DE1_CHARAC_WATER_LEVEL 0xA011

typedef struct
{
    uint16_t uuid;
    uint16_t handle;
    char *name;
} de1_charac_t;

static de1_charac_t de1_characs[] = {
    {0xa001, 0, "versions"},
    {DE1_CHARAC_STATE, 0, "state"},
    {DE1_CHARAC_MEMORY_READ, 0, "read_from_memory"},
    {DE1_CHARAC_MEMORY_WRITE, 0, "write_to_memory"},
    {0xa009, 0, "fw_map_request"},
    {DE1_CHARAC_SHOT_SETTINGS, 0, "shot_settings"},
    {DE1_CHARAC_SHOT_INFO, 0, "shot_info"},
    {DE1_CHARAC_STATE_INFO, 0, "state_info"},
    {DE1_CHARAC_SHOT_DESC, 0, "shot_descr"},
    {DE1_CHARAC_SHOT_FRAME, 0, "shot_frame"},
    {DE1_CHARAC_WATER_LEVEL, 0, "water_level"},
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

void ble_de1_connect(void);
void ble_de1_disconnect(void);

void ble_de1_write_char(uint8_t write_data[], int len, uint16_t char_handle);
void ble_de1_read_char(de1_charac_t *charac);
de1_charac_t *ble_find_charac_by_uuid(uint16_t uuid);
de1_charac_t *ble_find_charac_by_handle(uint16_t handle);
bool ble_lock(int timeout_ms, char *loc);
void ble_unlock();