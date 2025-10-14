#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_gattc_api.h"
#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatt_defs.h"
#include "esp_bt_main.h"
#include "esp_gatt_common_api.h"
#include "esp_log.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief BLE GATT client profile identifiers
 *
 * Enumeration of supported BLE device profiles for GATT client connections.
 * Each profile corresponds to a specific device type with its own service
 * discovery, characteristic mapping, and event handling.
 */
typedef enum
{
    PROFILE_DE1_APP_ID = 0,          ///< DE1 espresso machine profile
    PROFILE_DECENT_SCALE_APP_ID = 1, ///< Decent scale profile
    PROFILE_NUM = 2                  ///< Total number of profiles (must be last)
} ble_profile_id_t;

typedef struct
{
    uint16_t uuid;
    uint16_t handle;
    char *name;
} de1_charac_t;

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

/* One gatt-based profile one app_id and one gattc_if, this array will store the gattc_if returned by ESP_GATTS_REG_EVT */
extern struct gattc_profile_inst gl_profile_tab[PROFILE_NUM];

// enum unit_t
// {
//     GRAM,
//     OUNCE,
// };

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

void ble_de1_write_char(uint8_t write_data[], int len, uint16_t char_handle);
void ble_de1_read_char(de1_charac_t *charac);
de1_charac_t *ble_find_charac_by_uuid(de1_charac_t *characs, int characs_len, uint16_t uuid);
de1_charac_t *ble_find_charac_by_handle(de1_charac_t *characs, int characs_len, uint16_t handle);
void de1_ble_init();
bool ble_lock(int timeout_ms, char *loc);
void ble_unlock();
void uuid128_to_string(const uint8_t *uuid128, char *str_buf, size_t buf_size);
esp_err_t get_char_handle(esp_gattc_char_elem_t *characs, int len, uint16_t charac_uuid16, uint16_t *charac_handle);
// Service discovery status getters
bool is_de1_service_discovered(void);
bool is_decent_scale_service_discovered(void);

// Service discovery status setters
void set_de1_service_discovered(bool discovered);
void set_decent_scale_service_discovered(bool discovered);
void ble_connect(void);
void start_scan(void);
void set_is_ble_connecting(bool v);
esp_err_t ble_reconnect_device(ble_profile_id_t profile_id);
bool is_bde_equal(esp_bd_addr_t addr1, esp_bd_addr_t addr2);

#ifdef __cplusplus
}
#endif
