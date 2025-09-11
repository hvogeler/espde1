
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include "../ble.h"
#include "de1_ble.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "machine/de1_state.h"
#include "machine/de1_machine.h"
#include "machine/de1_water_level.h"
#include "shot/de1_shot_info.h"
#include "shot/de1_shot_settings.h"
#include "global_constants.h"
#include "ui/ui_actor.h"

#define LOG_VERBOSE 0

#define DE1_SERVICE_UUID 0xA000
#define NOTIFY_CHAR_UUID 0xFFF4
#define INVALID_HANDLE 0
#if CONFIG_EXAMPLE_INIT_DEINIT_LOOP
#define EXAMPLE_TEST_COUNT 50
#endif

de1_charac_t de1_characs[] = {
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

static char remote_device_name[ESP_BLE_ADV_NAME_LEN_MAX] = "DE1";
static bool get_server = false;
static esp_gattc_char_elem_t *char_elem_result = NULL;
static esp_gattc_descr_elem_t *descr_elem_result = NULL;

/* Declare static functions */
static void esp_gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param);
static void esp_gattc_cb(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param);
static void gattc_profile_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param);

static char *TAG = "de1_ble";

static de1_state_t previous_state = DE1_STATE_IDLE;
static de1_substate_t previous_substate = DE1_SUBSTATE_REFILL;

static esp_bt_uuid_t notify_descr_uuid = {
    .len = ESP_UUID_LEN_16,
    .uuid = {
        .uuid16 = ESP_GATT_UUID_CHAR_CLIENT_CONFIG,
    },
};

static esp_ble_scan_params_t ble_scan_params = {
    .scan_type = BLE_SCAN_TYPE_ACTIVE,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
    .scan_interval = 0x50,
    .scan_window = 0x30,
    .scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE};

static void shot_info_dump(de1_shot_info_t *shot_info)
{
#if LOG_SHOT_INFO
    char *shot_info_log = de1_shot_info_print(shot_info);
    ESP_LOGI(TAG, "Shot_Info: \n%s\n", shot_info_log);
    heap_caps_free(shot_info_log);
#endif
}

void de1_ble_init()
{
    gl_profile_tab[PROFILE_DE1_APP_ID].gattc_cb = gattc_profile_event_handler;
    gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if = ESP_GATT_IF_NONE; /* Not get the gatt_if, so initial is ESP_GATT_IF_NONE */
    gl_profile_tab[PROFILE_DE1_APP_ID].characs = de1_characs;
}

// de1_charac_t *ble_find_charac_by_uuid(uint16_t uuid)
// {
//     size_t char_count = sizeof(de1_characs) / sizeof(de1_charac_t);

//     for (size_t i = 0; i < char_count; i++)
//     {
//         if (de1_characs[i].uuid == uuid)
//         {
//             return &de1_characs[i];
//         }
//     }
//     return NULL; // Not found
// }

// de1_charac_t *ble_find_charac_by_handle(uint16_t handle)
// {
//     size_t char_count = sizeof(de1_characs) / sizeof(de1_charac_t);

//     for (size_t i = 0; i < char_count; i++)
//     {
//         if (de1_characs[i].handle == handle)
//         {
//             return &de1_characs[i];
//         }
//     }
//     return NULL; // Not found
// }

// esp_err_t get_charac_handle(uint16_t uuid, uint16_t *handle)
// {
//     de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, uuid);
//     if (!charac)
//     {
//         return ESP_FAIL;
//     }
//     *handle = charac->handle;
//     return ESP_OK;
// }

// void uuid128_to_string(const uint8_t *uuid128, char *str_buf, size_t buf_size)
// {
//     // UUID128 format: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
//     // ESP-IDF stores UUID128 in little-endian format
//     snprintf(str_buf, buf_size,
//              "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
//              uuid128[15], uuid128[14], uuid128[13], uuid128[12],                      // bytes 15-12
//              uuid128[11], uuid128[10],                                                // bytes 11-10
//              uuid128[9], uuid128[8],                                                  // bytes 9-8
//              uuid128[7], uuid128[6],                                                  // bytes 7-6
//              uuid128[5], uuid128[4], uuid128[3], uuid128[2], uuid128[1], uuid128[0]); // bytes 5-0
// }

// esp_err_t get_char_handle(esp_gattc_char_elem_t *characs, int len, uint16_t charac_uuid16, uint16_t *charac_handle)
// {
//     for (int i = 0; i < len; i++)
//     {
//         if (characs[i].uuid.uuid.uuid16 == charac_uuid16)
//         {
//             *charac_handle = characs[i].char_handle;
//             return ESP_OK;
//         }
//     }
//     return ESP_FAIL;
// }

static esp_gatt_status_t write_CCC_desc(esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *p_data)
{
    uint16_t count = 0;
    uint16_t notify_en = 1;
    esp_gatt_status_t ret_status = esp_ble_gattc_get_attr_count(gattc_if,
                                                                gl_profile_tab[PROFILE_DE1_APP_ID].conn_id,
                                                                ESP_GATT_DB_DESCRIPTOR,
                                                                gl_profile_tab[PROFILE_DE1_APP_ID].service_start_handle,
                                                                gl_profile_tab[PROFILE_DE1_APP_ID].service_end_handle,
                                                                ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_STATE_INFO)->handle,
                                                                // gl_profile_tab[PROFILE_DE1_APP_ID].state_info_char_handle,
                                                                &count);
    if (ret_status != ESP_GATT_OK)
    {
        ESP_LOGE(TAG, "esp_ble_gattc_get_attr_count error");
        return ret_status;
    }
    if (count > 0)
    {
        ESP_LOGI(TAG, "%d state_info attributes", count);
        descr_elem_result = malloc(sizeof(esp_gattc_descr_elem_t) * count);
        if (!descr_elem_result)
        {
            ESP_LOGE(TAG, "malloc error, gattc no mem");
            return ESP_GATT_ERR_UNLIKELY;
        }
        else
        {
            ret_status = esp_ble_gattc_get_descr_by_char_handle(gattc_if,
                                                                gl_profile_tab[PROFILE_DE1_APP_ID].conn_id,
                                                                p_data->reg_for_notify.handle,
                                                                notify_descr_uuid,
                                                                descr_elem_result,
                                                                &count);
            if (ret_status != ESP_GATT_OK)
            {
                ESP_LOGE(TAG, "esp_ble_gattc_get_descr_by_char_handle error");
                free(descr_elem_result);
                descr_elem_result = NULL;
                return ret_status;
            }
            ESP_LOGI(TAG, "Found %d descriptors: %04X", count, descr_elem_result[0].uuid.uuid.uuid16);
            /* Every char has only one descriptor in our 'ESP_GATTS_DEMO' demo, so we used first 'descr_elem_result' */
            if (count > 0 && descr_elem_result[0].uuid.len == ESP_UUID_LEN_16 && descr_elem_result[0].uuid.uuid.uuid16 == ESP_GATT_UUID_CHAR_CLIENT_CONFIG)
            {
                ret_status = esp_ble_gattc_write_char_descr(gattc_if,
                                                            gl_profile_tab[PROFILE_DE1_APP_ID].conn_id,
                                                            descr_elem_result[0].handle,
                                                            sizeof(notify_en),
                                                            (uint8_t *)&notify_en,
                                                            ESP_GATT_WRITE_TYPE_RSP,
                                                            ESP_GATT_AUTH_REQ_NONE);
            }

            if (ret_status != ESP_GATT_OK)
            {
                ESP_LOGE(TAG, "esp_ble_gattc_write_char_descr error");
            }

            /* free descr_elem_result */
            free(descr_elem_result);
        }
    }
    else
    {
        ESP_LOGE(TAG, "descr not found");
    }
    return ESP_GATT_OK;
}

static void store_char_handle_from_ble(esp_gattc_char_elem_t *char_elem_result, int count, uint16_t charac_uuid)
{
    uint16_t tmp_handle = 0;
    ESP_ERROR_CHECK(get_char_handle(char_elem_result, count, charac_uuid, &tmp_handle));
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(de1_characs, count, charac_uuid);
    if (tmp_charac)
    {
        tmp_charac->handle = tmp_handle;
        ESP_LOGI(TAG, "set %-14s, uuid: %04x, charac handle: %d, gattc_if: %d", tmp_charac->name, tmp_charac->uuid, tmp_charac->handle, gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if);
    }
    else
    {
        ESP_LOGE(TAG, "Charac not found for uuid 0x%04X", charac_uuid);
    }
}

/// @brief detect state change like when changing to espresso pouring.
/// Proplem is that state changes are complex sometimes involving the substate
/// Only consider the following states:
///   - DE1_STATE_ESPRESSO
///   - DE1_STATE_HOT_WATER
///   - DE1_STATE_HOT_WATER_RINSE
///   - DE1_STATE_STEAM
/// For states DE1_STATE_HOT_WATER, DE1_STATE_HOT_WATER_RINSE and DE1_STATE_STEAM consider only a state change of
///   major state. This is easy.
/// For DE1_STATE_ESPRESSO only consider a change from DE1_STATE_ESPRESS/any_substate to
///   DE1_STATE_ESPRESSO/DE1_SUBSTATE_PREINFUSION or
///   DE1_STATE_ESPRESSO/DE1_SUBSTATE_POURING
/// to be state changes.
/// @param state
/// @param substate
/// @return
static bool is_state_change(de1_state_t new_state, de1_substate_t new_substate)
{
    if (new_state != DE1_STATE_ESPRESSO &&
        new_state != DE1_STATE_HOT_WATER &&
        new_state != DE1_STATE_HOT_WATER_RINSE &&
        new_state != DE1_STATE_STEAM)
    {
        previous_state = new_state;
        previous_substate = DE1_SUBSTATE_REFILL;
        return false;
    }

    if (new_state == DE1_STATE_HOT_WATER || new_state == DE1_STATE_HOT_WATER_RINSE || new_state == DE1_STATE_STEAM)
    {
        if (previous_state != new_state)
        {
            previous_state = new_state;
            previous_substate = DE1_SUBSTATE_REFILL;
            return true;
        }
    }

    if (new_state == DE1_STATE_ESPRESSO)
    {
        if (new_substate == DE1_SUBSTATE_POURING || new_substate == DE1_SUBSTATE_PREINFUSION)
        {
            if (previous_state != new_state && (previous_substate != DE1_SUBSTATE_POURING || previous_substate != DE1_SUBSTATE_PREINFUSION))
            {
                previous_state = new_state;
                previous_substate = new_substate;
                return true;
            }
        }
    }
    return false;
}

// GATT Profile Specific Handler
static void gattc_profile_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param)
{
    esp_ble_gattc_cb_param_t *p_data = (esp_ble_gattc_cb_param_t *)param;

    switch (event)
    {
    case ESP_GATTC_REG_EVT:
        ESP_LOGI(TAG, "GATT client register, status %d, app_id %d, gattc_if %d", param->reg.status, param->reg.app_id, gattc_if);
        esp_err_t scan_ret = esp_ble_gap_set_scan_params(&ble_scan_params);
        if (scan_ret)
        {
            ESP_LOGE(TAG, "set scan params error, error code = %x", scan_ret);
        }
        break;
    case ESP_GATTC_CONNECT_EVT:
    {
        ESP_LOGI(TAG, "Connected, conn_id %d, remote " ESP_BD_ADDR_STR "", p_data->connect.conn_id,
                 ESP_BD_ADDR_HEX(p_data->connect.remote_bda));
        gl_profile_tab[PROFILE_DE1_APP_ID].conn_id = p_data->connect.conn_id;
        memcpy(gl_profile_tab[PROFILE_DE1_APP_ID].remote_bda, p_data->connect.remote_bda, sizeof(esp_bd_addr_t));
        esp_err_t mtu_ret = esp_ble_gattc_send_mtu_req(gattc_if, p_data->connect.conn_id);
        if (mtu_ret)
        {
            ESP_LOGE(TAG, "Config MTU error, error code = %x", mtu_ret);
        }
        break;
    }
    case ESP_GATTC_OPEN_EVT:
        if (param->open.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Open failed, status %d", p_data->open.status);
            break;
        }
        ESP_LOGI(TAG, "Open successfully, MTU %u", p_data->open.mtu);
        break;
    case ESP_GATTC_DIS_SRVC_CMPL_EVT:
        if (param->dis_srvc_cmpl.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Service discover failed, status %d", param->dis_srvc_cmpl.status);
            break;
        }
        ESP_LOGI(TAG, "Service discover complete, conn_id %d", param->dis_srvc_cmpl.conn_id);
        esp_ble_gattc_search_service(gattc_if, param->dis_srvc_cmpl.conn_id, NULL);
        break;
    case ESP_GATTC_CFG_MTU_EVT:
        ESP_LOGI(TAG, "MTU exchange, status %d, MTU %d", param->cfg_mtu.status, param->cfg_mtu.mtu);
        break;
    case ESP_GATTC_SEARCH_RES_EVT:
    {
        ESP_LOGI(TAG, "Service search result, conn_id = %x, is primary service %d", p_data->search_res.conn_id, p_data->search_res.is_primary);
        ESP_LOGI(TAG, "start handle %d, end handle %d, current handle value %d", p_data->search_res.start_handle, p_data->search_res.end_handle, p_data->search_res.srvc_id.inst_id);
        esp_bt_uuid_t *uuid = &p_data->search_res.srvc_id.uuid;

        if (uuid->len == ESP_UUID_LEN_16)
        {
            ESP_LOGI(TAG, "UUID16: 0x%04x", uuid->uuid.uuid16);
        }

        if (uuid->len == ESP_UUID_LEN_32)
        {
            ESP_LOGI(TAG, "UUID32: 0x%08lx", uuid->uuid.uuid32);
        }

        if (uuid->len == ESP_UUID_LEN_128)
        {
            char uuid128_str[37] = {0};
            uuid128_to_string(uuid->uuid.uuid128, uuid128_str, sizeof(uuid128_str));
            ESP_LOGI(TAG, "UUID128 (LE): %s", uuid128_str);
        }
        if (p_data->search_res.srvc_id.uuid.len == ESP_UUID_LEN_16 && p_data->search_res.srvc_id.uuid.uuid.uuid16 == DE1_SERVICE_UUID)
        {
            ESP_LOGI(TAG, "*** Service found ***");
            get_server = true;
            gl_profile_tab[PROFILE_DE1_APP_ID].service_start_handle = p_data->search_res.start_handle;
            gl_profile_tab[PROFILE_DE1_APP_ID].service_end_handle = p_data->search_res.end_handle;
            ESP_LOGI(TAG, "UUID16: %x", p_data->search_res.srvc_id.uuid.uuid.uuid16);

            // Get all characteristics
        }
        break;
    }

    case ESP_GATTC_SEARCH_CMPL_EVT:
        if (p_data->search_cmpl.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Service search failed, status %x", p_data->search_cmpl.status);
            break;
        }
        if (p_data->search_cmpl.searched_service_source == ESP_GATT_SERVICE_FROM_REMOTE_DEVICE)
        {
            ESP_LOGI(TAG, "Get service information from remote device");
        }
        else if (p_data->search_cmpl.searched_service_source == ESP_GATT_SERVICE_FROM_NVS_FLASH)
        {
            ESP_LOGI(TAG, "Get service information from flash");
        }
        else
        {
            ESP_LOGI(TAG, "Unknown service source");
        }
        ESP_LOGI(TAG, "Service search complete");
        if (get_server)
        {
            uint16_t count = 0;
            esp_gatt_status_t status = esp_ble_gattc_get_attr_count(gattc_if,
                                                                    p_data->search_res.conn_id,
                                                                    ESP_GATT_DB_CHARACTERISTIC,
                                                                    gl_profile_tab[PROFILE_DE1_APP_ID].service_start_handle,
                                                                    gl_profile_tab[PROFILE_DE1_APP_ID].service_end_handle,
                                                                    INVALID_HANDLE,
                                                                    &count);
            if (status != ESP_GATT_OK)
            {
                ESP_LOGE(TAG, "esp_ble_gattc_get_attr_count error");
                break;
            }

            ESP_LOGI(TAG, "Found %d characteristics", count);
            if (count > 1)
            {

                char_elem_result = (esp_gattc_char_elem_t *)malloc(sizeof(esp_gattc_char_elem_t) * count);

                // Get all characteristics
                status = esp_ble_gattc_get_all_char(
                    gattc_if,
                    p_data->search_cmpl.conn_id,
                    gl_profile_tab[PROFILE_DE1_APP_ID].service_start_handle,
                    gl_profile_tab[PROFILE_DE1_APP_ID].service_end_handle,
                    char_elem_result,
                    &count,
                    0);

                if (status != ESP_GATT_OK)
                {
                    ESP_LOGE(TAG, "esp_ble_gattc_get_all_char error: %d", status);
                    free(char_elem_result);
                    break;
                }

                for (int i = 0; i < count; i++)
                {
                    ESP_LOGI(TAG, "  CHARAC: 0x%04x, handle: %d, props: 0x%02x", char_elem_result[i].uuid.uuid.uuid16, char_elem_result[i].char_handle, char_elem_result[i].properties);
                }

                if (!char_elem_result)
                {
                    ESP_LOGE(TAG, "gattc no mem");
                    break;
                }
                else
                {
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_STATE);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_STATE_INFO);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_SHOT_INFO);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_SHOT_SETTINGS);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_SHOT_FRAME);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_SHOT_DESC);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_MEMORY_READ);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_MEMORY_WRITE);
                    store_char_handle_from_ble(char_elem_result, count, DE1_CHARAC_WATER_LEVEL);

                    // Get Notification Characteristic (that sends the machine state)
                    status = esp_ble_gattc_register_for_notify(
                        gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
                        gl_profile_tab[PROFILE_DE1_APP_ID].remote_bda,
                        ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_STATE_INFO)->handle);

                    status = esp_ble_gattc_register_for_notify(
                        gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
                        gl_profile_tab[PROFILE_DE1_APP_ID].remote_bda,
                        ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_SHOT_INFO)->handle);

                    // de1_machine_sleep();

                    // Activate default profile 0 in the UI via uia actor
                    static int default_profile_idx = 0;
                    uia_cmd_t cmd;
                    uia_cmd_init(&cmd, UIA_WRITE, UIA_ACTIVATE_DEFAULT_PROFILE, &default_profile_idx, "ble-7");
                    uia_send(&cmd);
                    if (de1_machine_lock(1000, "ble-1"))
                    {
                        de1_set_is_ble_connected(true);
                        de1_machine_unlock();
                    }
                }
                free(char_elem_result);
            }
            else
            {
                ESP_LOGE(TAG, "no char found");
            }
        }
        break;
    case ESP_GATTC_REG_FOR_NOTIFY_EVT:
    {
        if (p_data->reg_for_notify.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Notification register failed, status %d", p_data->reg_for_notify.status);
        }
        else
        {
            ESP_LOGI(TAG, "Notification register successfully");
            esp_gatt_status_t ret = write_CCC_desc(gattc_if, p_data);
            if (ret != ESP_GATT_OK)
            {
                break;
            }
        }
        break;
    }
    case ESP_GATTC_NOTIFY_EVT:
        uint8_t *buf = p_data->notify.value;
        // Process machine state
        if (p_data->notify.handle == ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_STATE_INFO)->handle)
        {
            ESP_LOGI(TAG, "state_info notification: value_len = %d, handle = %d", p_data->notify.value_len, p_data->notify.handle);
            if (p_data->notify.value_len == 2)
            {
                ESP_LOGI(TAG, "Stateinfo: %04X", *buf);
                if (de1_machine_lock(1000, "ble-2"))
                {
                    de1_state_change_t chg = de1_machine_set_state(buf[0]);
                    de1_machine_set_substate(buf[1]);
                    de1_machine_unlock();
                }
            }
        }

        // Process shot_info data
        if (p_data->notify.handle == ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_SHOT_INFO)->handle)
        {
            de1_shot_info_t *shot_info = (de1_shot_info_t *)buf;

            de1_state_t state = DE1_STATE_SLEEP;
            de1_substate_t substate = DE1_SUBSTATE_HEATING;

            esp_err_t ret = get_machine_state(&state, &substate, "ble-3");
            if (ret == ESP_OK)
            {
                // Send shot info to UI via uia_actor
                uia_shot_info_t *uia_params = heap_caps_malloc(sizeof(uia_shot_info_t), MALLOC_CAP_SPIRAM);
                uia_params->is_start_new_espresso = is_state_change(state, substate);
                uia_params->state = state;
                uia_params->substate = substate;
                uia_params->shot_info = heap_caps_malloc(sizeof(de1_shot_info_t), MALLOC_CAP_SPIRAM);
                memcpy(uia_params->shot_info, shot_info, sizeof(de1_shot_info_t));

                uia_cmd_t cmd;
                uia_cmd_init(&cmd, UIA_WRITE, UIA_SHOT_INFO, uia_params, "ble-4");
                esp_err_t ret = uia_send(&cmd);
                if (ret != ESP_OK)
                {
                    heap_caps_free(uia_params->shot_info);
                    heap_caps_free(uia_params);
                }

                if (previous_state != state)
                {
                    shot_info_dump(shot_info);
                }
            }
        }
        break;
    case ESP_GATTC_WRITE_DESCR_EVT:
        if (p_data->write.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Descriptor write failed, status %x", p_data->write.status);
            break;
        }
        ESP_LOGI(TAG, "Descriptor write successfully");
        // uint8_t write_char_data[35];
        // for (int i = 0; i < sizeof(write_char_data); ++i)
        // {
        //     write_char_data[i] = i % 256;
        // }
        // esp_ble_gattc_write_char(gattc_if,
        //                          gl_profile_tab[PROFILE_DE1_APP_ID].conn_id,
        //                          gl_profile_tab[PROFILE_DE1_APP_ID].char_handle,
        //                          sizeof(write_char_data),
        //                          write_char_data,
        //                          ESP_GATT_WRITE_TYPE_RSP,
        //                          ESP_GATT_AUTH_REQ_NONE);
        break;
    case ESP_GATTC_READ_CHAR_EVT:
        if (p_data->read.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Characteristic read failed, status %x)", p_data->read.status);
            break;
        }

        de1_charac_t *charac = ble_find_charac_by_handle(de1_characs, DE1_CHARAC_NUM, p_data->read.handle);
        ESP_LOGI(TAG, "Characteristic %s/%04x/%d read", charac->name, charac->uuid, charac->handle);
        if (charac->uuid == DE1_CHARAC_SHOT_SETTINGS)
        {
            ESP_LOGI(TAG, "Shot Settings length: %d", p_data->read.value_len);
            if (p_data->read.value_len == sizeof(de1_shot_settings_t))
            {
                de1_shot_settings_t *settings = (de1_shot_settings_t *)p_data->read.value;
                ESP_LOGI(TAG, "\n%s\n", de1_shot_settings_print(settings));
            }
            else
            {
                ESP_LOGE(TAG, "Shot Settings value len %d is incorrect", p_data->read.value_len);
            }
        }

        if (charac->uuid == DE1_CHARAC_MEMORY_READ)
        {
            ESP_LOGI(TAG, "Memory Read len: %d", p_data->read.value_len);
            ESP_LOGI(TAG, "Memory Read value: %02x %02x %02x %02x %02x %02x %02x %02x %02x",
                     p_data->read.value[0],
                     p_data->read.value[1],
                     p_data->read.value[2],
                     p_data->read.value[3],
                     p_data->read.value[4],
                     p_data->read.value[5],
                     p_data->read.value[6],
                     p_data->read.value[7],
                     p_data->read.value[8]);
        }

        if (charac->uuid == DE1_CHARAC_WATER_LEVEL)
        {
            if (p_data->read.value_len == sizeof(de1_water_level_t))
            {
                de1_water_level_t *water_level = (de1_water_level_t *)p_data->read.value;
                ESP_LOGI(TAG, "Water Level: %.1f, refill at: %.1f", wl_get_current_water_level(water_level), wl_get_refill_water_level(water_level));
            }
            else
            {
                ESP_LOGE(TAG, "Water Level value len %d is incorrect", p_data->read.value_len);
            }
        }
        break;
    case ESP_GATTC_SRVC_CHG_EVT:
    {
        esp_bd_addr_t bda;
        memcpy(bda, p_data->srvc_chg.remote_bda, sizeof(esp_bd_addr_t));
        ESP_LOGI(TAG, "Service change from " ESP_BD_ADDR_STR "", ESP_BD_ADDR_HEX(bda));
        break;
    }
    case ESP_GATTC_WRITE_CHAR_EVT:
        if (p_data->write.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Characteristic write failed, status %x)", p_data->write.status);
            break;
        }
        ESP_LOGI(TAG, "Characteristic write successfully with handle: %d", p_data->write.handle);
        break;
    case ESP_GATTC_DISCONNECT_EVT:
        de1_set_is_ble_connected(false);
        get_server = false;
        esp_ble_gattc_close(gattc_if, p_data->disconnect.conn_id);
        ESP_LOGI(TAG, "Disconnected, remote " ESP_BD_ADDR_STR ", reason 0x%02x",
                 ESP_BD_ADDR_HEX(p_data->disconnect.remote_bda), p_data->disconnect.reason);

        break;
    default:
        break;
    }
}

static void esp_gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    uint8_t *adv_name = NULL;
    uint8_t adv_name_len = 0;
    switch (event)
    {
    case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
    {
        esp_ble_gap_start_scanning(0);
        break;
    }
    case ESP_GAP_BLE_SCAN_START_COMPLETE_EVT:
        // scan start complete event to indicate scan start successfully or failed
        if (param->scan_start_cmpl.status != ESP_BT_STATUS_SUCCESS)
        {
            ESP_LOGE(TAG, "Scanning start failed, status %x", param->scan_start_cmpl.status);
            break;
        }
        ESP_LOGI(TAG, "Scanning start successfully");

        break;
    case ESP_GAP_BLE_SCAN_RESULT_EVT:
    {
        esp_ble_gap_cb_param_t *scan_result = (esp_ble_gap_cb_param_t *)param;
        switch (scan_result->scan_rst.search_evt)
        {
        case ESP_GAP_SEARCH_INQ_RES_EVT:
            adv_name = esp_ble_resolve_adv_data_by_type(scan_result->scan_rst.ble_adv,
                                                        scan_result->scan_rst.adv_data_len + scan_result->scan_rst.scan_rsp_len,
                                                        ESP_BLE_AD_TYPE_NAME_CMPL,
                                                        &adv_name_len);
#if LOG_VERBOSE
            ESP_LOGI(TAG, "Scan result, device " ESP_BD_ADDR_STR ", name len %u", ESP_BD_ADDR_HEX(scan_result->scan_rst.bda), adv_name_len);
            ESP_LOG_BUFFER_CHAR(TAG, adv_name, adv_name_len);
#endif

#if CONFIG_EXAMPLE_DUMP_ADV_DATA_AND_SCAN_RESP
            if (scan_result->scan_rst.adv_data_len > 0)
            {
                ESP_LOGI(TAG, "adv data:");
                ESP_LOG_BUFFER_HEX(TAG, &scan_result->scan_rst.ble_adv[0], scan_result->scan_rst.adv_data_len);
            }
            if (scan_result->scan_rst.scan_rsp_len > 0)
            {
                ESP_LOGI(TAG, "scan resp:");
                ESP_LOG_BUFFER_HEX(TAG, &scan_result->scan_rst.ble_adv[scan_result->scan_rst.adv_data_len], scan_result->scan_rst.scan_rsp_len);
            }
#endif

            if (adv_name != NULL)
            {
                int remote_device_name_len = strlen(remote_device_name);
                if (remote_device_name_len == (adv_name_len - 1) && strncmp((char *)adv_name, remote_device_name, adv_name_len - 1) == 0)
                {
                    // Note: If there are multiple devices with the same device name, the device may connect to an unintended one.
                    // It is recommended to change the default device name to ensure it is unique.
                    if (de1_machine_lock(1000, "ble-5"))
                    {
                        if (!de1_get_is_ble_connected())
                        {
                            ESP_LOGI(TAG, "Device found %s", remote_device_name);
                            // de1_set_is_ble_connected(true);
                            ESP_LOGI(TAG, "Connect to the remote device");
                            esp_ble_gap_stop_scanning();
                            esp_ble_gatt_creat_conn_params_t creat_conn_params = {0};
                            memcpy(&creat_conn_params.remote_bda, scan_result->scan_rst.bda, ESP_BD_ADDR_LEN);
                            creat_conn_params.remote_addr_type = scan_result->scan_rst.ble_addr_type;
                            creat_conn_params.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
                            creat_conn_params.is_direct = true;
                            creat_conn_params.is_aux = false;
                            creat_conn_params.phy_mask = 0x0;
                            esp_ble_gattc_enh_open(gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
                                                   &creat_conn_params);
                        }
                        de1_machine_unlock();
                    }
                }
            }
            break;
        case ESP_GAP_SEARCH_INQ_CMPL_EVT:
            break;
        default:
            break;
        }
        break;
    }

    case ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT:
        if (param->scan_stop_cmpl.status != ESP_BT_STATUS_SUCCESS)
        {
            ESP_LOGE(TAG, "Scanning stop failed, status %x", param->scan_stop_cmpl.status);
            break;
        }
        ESP_LOGI(TAG, "Scanning stop successfully");
        break;

    case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
        if (param->adv_stop_cmpl.status != ESP_BT_STATUS_SUCCESS)
        {
            ESP_LOGE(TAG, "Advertising stop failed, status %x", param->adv_stop_cmpl.status);
            break;
        }
        ESP_LOGI(TAG, "Advertising stop successfully");
        break;
    case ESP_GAP_BLE_UPDATE_CONN_PARAMS_EVT:
        ESP_LOGI(TAG, "Connection params update, status %d, conn_int %d, latency %d, timeout %d",
                 param->update_conn_params.status,
                 param->update_conn_params.conn_int,
                 param->update_conn_params.latency,
                 param->update_conn_params.timeout);
        break;
    case ESP_GAP_BLE_SET_PKT_LENGTH_COMPLETE_EVT:
        ESP_LOGI(TAG, "Packet length update, status %d, rx %d, tx %d",
                 param->pkt_data_length_cmpl.status,
                 param->pkt_data_length_cmpl.params.rx_len,
                 param->pkt_data_length_cmpl.params.tx_len);
        break;
    default:
        break;
    }
}

// Main GATT handler
static void esp_gattc_cb(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param)
{
    // ESP_LOGI(TAG, "esp_gattc_cb() called");
    /* If event is register event, store the gattc_if for each profile */
    if (event == ESP_GATTC_REG_EVT)
    {
        if (param->reg.status == ESP_GATT_OK)
        {
            gl_profile_tab[param->reg.app_id].gattc_if = gattc_if;
        }
        else
        {
            ESP_LOGI(TAG, "reg app failed, app_id %04x, status %d",
                     param->reg.app_id,
                     param->reg.status);
            return;
        }
    }

    /* If the gattc_if equal to profile A, call profile A cb handler,
     * so here call each profile's callback */
    do
    {
        int idx;
        for (idx = 0; idx < PROFILE_NUM; idx++)
        {
            if (gattc_if == ESP_GATT_IF_NONE || /* ESP_GATT_IF_NONE, not specify a certain gatt_if, need to call every profile cb function */
                gattc_if == gl_profile_tab[idx].gattc_if)
            {
                if (gl_profile_tab[idx].gattc_cb)
                {
                    gl_profile_tab[idx].gattc_cb(event, gattc_if, param);
                }
            }
        }
    } while (0);
}

void ble_de1_connect(void)
{
    if (gl_profile_tab[0].gattc_if != ESP_GATT_IF_NONE)
    {
        esp_err_t ret = esp_ble_gattc_open(
            gl_profile_tab[0].gattc_if,
            gl_profile_tab[0].remote_bda,
            BLE_ADDR_TYPE_PUBLIC,
            true);
        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "BLE connect call failed");
        }
        return;
    }

    // Initialize NVS.
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ret = esp_bt_controller_init(&bt_cfg);
    if (ret)
    {
        ESP_LOGE(TAG, "%s initialize controller failed: %s", __func__, esp_err_to_name(ret));
        return;
    }

    ret = esp_bt_controller_enable(ESP_BT_MODE_BLE);
    if (ret)
    {
        ESP_LOGE(TAG, "%s enable controller failed: %s", __func__, esp_err_to_name(ret));
        return;
    }

    ret = esp_bluedroid_init();
    if (ret)
    {
        ESP_LOGE(TAG, "%s init bluetooth failed: %s", __func__, esp_err_to_name(ret));
        return;
    }

    ret = esp_bluedroid_enable();
    if (ret)
    {
        ESP_LOGE(TAG, "%s enable bluetooth failed: %s", __func__, esp_err_to_name(ret));
        return;
    }

    // Note: Avoid performing time-consuming operations within callback functions.
    // Register the callback function to the gap module
    ret = esp_ble_gap_register_callback(esp_gap_cb);
    if (ret)
    {
        ESP_LOGE(TAG, "%s gap register failed, error code = %x", __func__, ret);
        return;
    }

    // Register the callback function to the gattc module
    ret = esp_ble_gattc_register_callback(esp_gattc_cb);
    if (ret)
    {
        ESP_LOGE(TAG, "%s gattc register failed, error code = %x", __func__, ret);
        return;
    }

    ret = esp_ble_gattc_app_register(PROFILE_DE1_APP_ID);
    if (ret)
    {
        ESP_LOGE(TAG, "%s gattc app register failed, error code = %x", __func__, ret);
    }

    esp_err_t local_mtu_ret = esp_ble_gatt_set_local_mtu(500);
    if (local_mtu_ret)
    {
        ESP_LOGE(TAG, "set local  MTU failed, error code = %x", local_mtu_ret);
    }

    ret = esp_ble_gap_set_scan_params(&ble_scan_params);
    if (ret)
    {
        ESP_LOGE(TAG, "Set scan params failed: %s", esp_err_to_name(ret));
        return;
    }

    /*
     * This code is intended for debugging and prints all HCI data.
     * To enable it, turn on the "BT_HCI_LOG_DEBUG_EN" configuration option.
     * The output HCI data can be parsed using the script:
     * esp-idf/tools/bt/bt_hci_to_btsnoop.py.
     * For detailed instructions, refer to esp-idf/tools/bt/README.md.
     */

    /*
    while (1) {
        extern void bt_hci_log_hci_data_show(void);
        extern void bt_hci_log_hci_adv_show(void);
        bt_hci_log_hci_data_show();
        bt_hci_log_hci_adv_show();
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    */
}

void ble_de1_disconnect(void)
{
    if (de1_machine_lock(1000, "ble-6"))
    {
        if (de1_get_is_ble_connected())
        {
            ESP_LOGI(TAG, "Disconnecting from device...");

            esp_err_t ret = esp_ble_gattc_close(
                gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
                gl_profile_tab[PROFILE_DE1_APP_ID].conn_id);

            if (ret != ESP_OK)
            {
                ESP_LOGE(TAG, "Disconnect failed: %s", esp_err_to_name(ret));
            }
            else
            {
                ESP_LOGI(TAG, "Disconnect request sent");
            }
        }
        else
        {
            ESP_LOGW(TAG, "Not connected to any device");
        }
        de1_machine_unlock();
    }
}

void ble_de1_write_char(uint8_t write_data[], int len, uint16_t char_handle)
{
    de1_charac_t *charac = ble_find_charac_by_handle(de1_characs, DE1_CHARAC_NUM, char_handle);
    uint16_t uuid = 0;
    char *name = NULL;
    if (charac)
    {
        uuid = charac->uuid;
        name = charac->name;
    }
    ESP_LOGI(TAG, "About to write %d bytes to charac %s/%04x/%d", len, name, uuid, char_handle);
    esp_err_t ret = esp_ble_gattc_write_char(
        gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
        gl_profile_tab[PROFILE_DE1_APP_ID].conn_id,
        char_handle,
        len, // don't use sizeof(write_data) here because it will be 4 (sizeof pointer type)
        write_data,
        ESP_GATT_WRITE_TYPE_NO_RSP,
        // ESP_GATT_WRITE_TYPE_RSP,
        ESP_GATT_AUTH_REQ_NONE);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Write to set charact with handle %d failed", char_handle);
    }
}

void ble_de1_read_char(de1_charac_t *charac)
{
    esp_err_t ret = esp_ble_gattc_read_char(
        gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
        gl_profile_tab[PROFILE_DE1_APP_ID].conn_id,
        charac->handle,
        ESP_GATT_AUTH_REQ_NONE);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Read charact %s/%04x with handle %d failed", charac->name, charac->uuid, charac->handle);
    }
}
