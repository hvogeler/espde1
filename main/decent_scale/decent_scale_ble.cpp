
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include "../ble.h"
#include "decent_scale_ble.h"
#include "scale.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "global_constants.h"
#include "ui/ui_actor.h"

#define LOG_VERBOSE 0

#define SCALE_SERVICE_UUID 0xFFF0
#define NOTIFY_CHAR_UUID 0xFFF4
#define INVALID_HANDLE 0
#if CONFIG_EXAMPLE_INIT_DEINIT_LOOP
#define EXAMPLE_TEST_COUNT 50
#endif

de1_charac_t ds_characs[] = {
    {DECENT_SCALE_CHARAC_SET, 0, "set"},
    {DECENT_SCALE_CHARAC_NOTIFY, 0, "notify"},
};

// static char remote_device_name[ESP_BLE_ADV_NAME_LEN_MAX] = "Decent Scale";
static esp_gattc_char_elem_t *char_elem_result = NULL;
static esp_gattc_descr_elem_t *descr_elem_result = NULL;

/* Declare static functions */
// static void esp_gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param);
// static void esp_gattc_cb(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param);
static void gattc_profile_event_handler_scale(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param);

static char *TAG = "decent_scale_ble";

static esp_bt_uuid_t notify_descr_uuid = {
    .len = ESP_UUID_LEN_16,
    .uuid = {
        .uuid16 = ESP_GATT_UUID_CHAR_CLIENT_CONFIG,
    },
};

void ds_ble_init()
{
    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_cb = gattc_profile_event_handler_scale;
    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if = ESP_GATT_IF_NONE; /* Not get the gatt_if, so initial is ESP_GATT_IF_NONE */
    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].characs = ds_characs;
}

void init_scale()
{
    vTaskDelay(pdMS_TO_TICKS(100));
    scale_tare();
    vTaskDelay(pdMS_TO_TICKS(100));
    scale_led_on_gram();
    vTaskDelay(pdMS_TO_TICKS(100));
    scale_tare();
}

static esp_gatt_status_t write_CCC_desc(esp_gatt_if_t gattc_if, uint16_t char_handle)
{
    uint16_t count = 0;
    uint16_t notify_en = 1;
    esp_gatt_status_t ret_status = esp_ble_gattc_get_attr_count(gattc_if,
                                                                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id,
                                                                ESP_GATT_DB_DESCRIPTOR,
                                                                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_start_handle,
                                                                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_end_handle,
                                                                char_handle,
                                                                &count);
    if (ret_status != ESP_GATT_OK)
    {
        ESP_LOGE(TAG, "esp_ble_gattc_get_attr_count error");
        return ret_status;
    }
    if (count > 0)
    {
        ESP_LOGI(TAG, "%d state_info attributes", count);
        descr_elem_result = static_cast<esp_gattc_descr_elem_t *>(malloc(sizeof(esp_gattc_descr_elem_t) * count));
        if (!descr_elem_result)
        {
            ESP_LOGE(TAG, "malloc error, gattc no mem");
            return ESP_GATT_ERR_UNLIKELY;
        }
        else
        {
            ret_status = esp_ble_gattc_get_descr_by_char_handle(gattc_if,
                                                                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id,
                                                                char_handle,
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
                ret_status = static_cast<esp_gatt_status_t>(esp_ble_gattc_write_char_descr(gattc_if,
                                                            gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id,
                                                            descr_elem_result[0].handle,
                                                            sizeof(notify_en),
                                                            (uint8_t *)&notify_en,
                                                            ESP_GATT_WRITE_TYPE_RSP,
                                                            ESP_GATT_AUTH_REQ_NONE));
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
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, charac_uuid);
    if (tmp_charac)
    {
        tmp_charac->handle = tmp_handle;
        ESP_LOGI(TAG, "set %-14s, uuid: %04x, charac handle: %d, gattc_if: %d", tmp_charac->name, tmp_charac->uuid, tmp_charac->handle, gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if);
    }
    else
    {
        ESP_LOGE(TAG, "Charac not found for uuid 0x%04X", charac_uuid);
    }
}

// GATT Profile Specific Handler
static void gattc_profile_event_handler_scale(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *p_data)
{
    // esp_ble_gattc_cb_param_t *p_data = (esp_ble_gattc_cb_param_t *)param;
    switch (event)
    {
    case ESP_GATTC_REG_EVT:
        ESP_LOGI(TAG, "GATT client register, status %d, app_id %d, gattc_if %d", p_data->reg.status, p_data->reg.app_id, gattc_if);
        // esp_err_t scan_ret = esp_ble_gap_set_scan_params(&ble_scan_params);
        // if (scan_ret)
        // {
        //     ESP_LOGE(TAG, "set scan params error, error code = %x", scan_ret);
        // }
        break;
    case ESP_GATTC_CONNECT_EVT:
    {
        if (scale_get_is_ble_connected() && memcmp(p_data->connect.remote_bda, gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].remote_bda, sizeof(esp_bd_addr_t)) != 0)
        {
            ESP_LOGI(TAG, "Ignore Connect EVT for gattc_if %d. This is not for decent scale.", gattc_if);
            break;
        }
        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id = p_data->connect.conn_id;
        memcpy(gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].remote_bda, p_data->connect.remote_bda, sizeof(esp_bd_addr_t));
        esp_err_t mtu_ret = esp_ble_gattc_send_mtu_req(gattc_if, p_data->connect.conn_id);
        if (mtu_ret)
        {
            ESP_LOGE(TAG, "Config MTU error, error code = %x", mtu_ret);
        }
        set_is_ble_connecting(false);

        ESP_LOGI(TAG, "Connected, conn_id %d, remote " ESP_BD_ADDR_STR "", p_data->connect.conn_id,
                 ESP_BD_ADDR_HEX(p_data->connect.remote_bda));
        break;
    }
    case ESP_GATTC_OPEN_EVT:
        if (p_data->open.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Open failed, status %d", p_data->open.status);
            // set_conn_device_decent_scale(false);
            break;
        }
        ESP_LOGI(TAG, "Open EVT, gatt_if %d, conn_id %d, remote " ESP_BD_ADDR_STR "", gattc_if, p_data->open.conn_id,
                 ESP_BD_ADDR_HEX(p_data->open.remote_bda));
        ESP_LOGI(TAG, "Open successfully, MTU %u", p_data->open.mtu);
        break;
    case ESP_GATTC_DIS_SRVC_CMPL_EVT:
        if (p_data->dis_srvc_cmpl.status != ESP_GATT_OK)
        {
            ESP_LOGE(TAG, "Service discover failed, status %d", p_data->dis_srvc_cmpl.status);
            break;
        }
        ESP_LOGI(TAG, "Service discover complete, conn_id %d", p_data->dis_srvc_cmpl.conn_id);
        esp_ble_gattc_search_service(gattc_if, p_data->dis_srvc_cmpl.conn_id, NULL);
        break;
    case ESP_GATTC_CFG_MTU_EVT:
        ESP_LOGI(TAG, "MTU exchange, status %d, MTU %d", p_data->cfg_mtu.status, p_data->cfg_mtu.mtu);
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
        if (p_data->search_res.srvc_id.uuid.len == ESP_UUID_LEN_16 && p_data->search_res.srvc_id.uuid.uuid.uuid16 == SCALE_SERVICE_UUID)
        {
            ESP_LOGI(TAG, "*** Decent Scale Service found ***");
            set_decent_scale_service_discovered(true);
            gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_start_handle = p_data->search_res.start_handle;
            gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_end_handle = p_data->search_res.end_handle;
            ESP_LOGI(TAG, "UUID16: %x", p_data->search_res.srvc_id.uuid.uuid.uuid16);

            // Get all characteristics
        }
        break;
    }

    case ESP_GATTC_SEARCH_CMPL_EVT:
        ESP_LOGI(TAG, "SEARCH_CMPL EVT, gatt_if %d, conn_id %d, searchres_connid %d",
                 gattc_if,
                 p_data->search_cmpl.conn_id,
                 p_data->search_cmpl.conn_id);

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
        if (is_decent_scale_service_discovered())
        {
            ESP_LOGI(TAG, "---- GATTIF = %d ----", gattc_if);
            uint16_t count = 0;
            esp_gatt_status_t status = esp_ble_gattc_get_attr_count(gattc_if,
                                                                    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id, // p_data->search_res.conn_id,
                                                                    ESP_GATT_DB_CHARACTERISTIC,
                                                                    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_start_handle,
                                                                    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_end_handle,
                                                                    INVALID_HANDLE,
                                                                    &count);
            if (status != ESP_GATT_OK)
            {
                ESP_LOGE(TAG, "esp_ble_gattc_get_attr_count error");
                break;
            }

            ESP_LOGI(TAG, "Found %d characteristics", count);
            if (count > 0)
            {

                char_elem_result = (esp_gattc_char_elem_t *)malloc(sizeof(esp_gattc_char_elem_t) * count);

                // Get all characteristics
                status = esp_ble_gattc_get_all_char(
                    gattc_if,
                    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id, // p_data->search_cmpl.conn_id,
                    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_start_handle,
                    gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].service_end_handle,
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
                    store_char_handle_from_ble(char_elem_result, count, DECENT_SCALE_CHARAC_SET);
                    store_char_handle_from_ble(char_elem_result, count, DECENT_SCALE_CHARAC_NOTIFY);

                    // Get Notification Characteristic (that sends the machine state)
                    status = static_cast<esp_gatt_status_t>(esp_ble_gattc_register_for_notify(
                        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if,
                        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].remote_bda,
                        ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_NOTIFY)->handle));
                    if (scale_lock(1000, "ds_ble-1"))
                    {

                        scale_set_is_ble_connected(true);
                        scale_unlock();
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
            esp_gatt_status_t ret = write_CCC_desc(gattc_if, p_data->reg_for_notify.handle);
            if (ret != ESP_GATT_OK)
            {
                break;
            }
            init_scale();
        }
        break;
    }

    // TODO: Weight reporting to notification not sent if scale was turned on when app was started
    case ESP_GATTC_NOTIFY_EVT:
        // Process machine state
        // ESP_LOGI(TAG, "ESP_GATTC_NOTIFY_EVT, receive notify value len %d, handle %d, mac " ESP_BD_ADDR_STR "",
        //          p_data->notify.value_len,
        //          p_data->notify.handle,
        //          ESP_BD_ADDR_HEX(p_data->notify.remote_bda));
        if (p_data->notify.handle == ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_NOTIFY)->handle)
        {
            // ESP_LOGI(TAG, "scale notification: value_len = %d, handle = %d", p_data->notify.value_len, p_data->notify.handle);
            uint8_t *buf = p_data->notify.value;
            if (p_data->notify.value_len > 3 && buf[1] != 0xaa)
            {
                uint16_t highByte = (uint16_t)buf[2];
                uint16_t lowByte = (uint16_t)buf[3];
                int16_t weight10 = (highByte << 8) + lowByte;
                if (scale_lock(1000, "ds_ble-1"))
                {
                    scale_set_weight(((double)weight10) / 10);
                    // ESP_LOGI(TAG, "Weight: %d / %.1fg", weight10, ds_get_weight());
                    scale_unlock();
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
        //                          gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id,
        //                          gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].char_handle,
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
        // start_scan();
        if (scale_get_is_ble_connected() && !is_bde_equal(p_data->disconnect.remote_bda, gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].remote_bda))
        {
            ESP_LOGI(TAG, "Ignore Disconnect EVT for gattc_if %d. This is not for decent scale.", gattc_if);
            break;
        }
        if (scale_lock(1000, "ds_ble-1"))
        {
            scale_set_is_ble_connected(false);
            scale_unlock();
        }
        // set_conn_device_decent_scale(false);
        set_decent_scale_service_discovered(false);
        esp_ble_gattc_close(gattc_if, p_data->disconnect.conn_id);
        ESP_LOGI(TAG, "Disconnected, remote " ESP_BD_ADDR_STR ", reason 0x%02x",
                 ESP_BD_ADDR_HEX(p_data->disconnect.remote_bda), p_data->disconnect.reason);

        break;
    default:
        break;
    }
}

void ble_ds_disconnect(void)
{
    if (scale_lock(1000, "ble-6"))
    {
        if (scale_get_is_ble_connected())
        {
            ESP_LOGI(TAG, "Disconnecting from device...");

            esp_err_t ret = esp_ble_gattc_close(
                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if,
                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id);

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
        scale_unlock();
    }
}

void ble_ds_write_char(uint8_t write_data[], int len, uint16_t char_handle)
{
    de1_charac_t *charac = ble_find_charac_by_handle(ds_characs, DECENT_SCALE_CHARAC_NUM, char_handle);
    uint16_t uuid = 0;
    char *name = NULL;
    if (charac)
    {
        uuid = charac->uuid;
        name = charac->name;
    }
    else
    {
        ESP_LOGE(TAG, "Charac not found for handle %d", char_handle);
        return;
    }
    ESP_LOGI(TAG, "About to write %d bytes to charac %s/%04x/%d", len, name, uuid, char_handle);
    esp_err_t ret = esp_ble_gattc_write_char(
        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if,
        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id,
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

void ble_ds_read_char(de1_charac_t *charac)
{
    esp_err_t ret = esp_ble_gattc_read_char(
        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if,
        gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].conn_id,
        charac->handle,
        ESP_GATT_AUTH_REQ_NONE);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Read charact %s/%04x with handle %d failed", charac->name, charac->uuid, charac->handle);
    }
}

esp_err_t ble_ds_reconnect(void)
{
    return ble_reconnect_device(PROFILE_DECENT_SCALE_APP_ID);
}
