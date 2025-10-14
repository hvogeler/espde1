#include "ble.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "de1/machine/de1_machine.h"
#include "decent_scale/scale.h"
#include "util.h"
#include "global_constants.h"

#define LOG_VERBOSE 0

static char *TAG = "ble";

struct gattc_profile_inst gl_profile_tab[PROFILE_NUM];
static SemaphoreHandle_t ble_mutex = NULL;

static esp_ble_scan_params_t ble_scan_params = {
    .scan_type = BLE_SCAN_TYPE_ACTIVE,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
    .scan_interval = 0x50,
    .scan_window = 0x30,
    .scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE};

static char remote_device_name_de1[ESP_BLE_ADV_NAME_LEN_MAX] = "DE1";
static char remote_device_name_decent_scale[ESP_BLE_ADV_NAME_LEN_MAX] = "Decent Scale";

// static bool conn_device_de1 = false;
// static bool conn_device_decent_scale = false;

static bool get_service_de1 = false;
static bool get_service_decent_scale = false;

static bool is_connecting = false;
static bool stop_scan_done = false;

bool ble_lock(int timeout_ms, char *loc)
{
    if (ble_mutex == NULL)
    {
        ble_mutex = xSemaphoreCreateMutex();
    }

    if (xSemaphoreTake(ble_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(TAG, "BLE lock refused at source_id: %s", loc);
        return false;
    }
    return false;
}

void ble_unlock()
{
    if (!ble_mutex)
    {
        ESP_LOGE(TAG, "Unlocking of uninitialized mutex failed. Call ble_lock() first");
        return;
    }
    xSemaphoreGive(ble_mutex);
}

// Getters
bool is_ble_connecting()
{
    return is_connecting;
}

void set_is_ble_connecting(bool v)
{
    is_connecting = v;
}

bool is_de1_service_discovered(void)
{
    return get_service_de1;
}

bool is_decent_scale_service_discovered(void)
{
    return get_service_decent_scale;
}

// Setters
void set_de1_service_discovered(bool discovered)
{
    get_service_de1 = discovered;
}

void set_decent_scale_service_discovered(bool discovered)
{
    get_service_decent_scale = discovered;
}

// void set_conn_device_de1(bool v)
// {
//     conn_device_de1 = v;
// }

// void set_conn_device_decent_scale(bool v)
// {
//     conn_device_decent_scale = v;
// }

// Start the complete ble scanning process
void start_scan(void)
{
    stop_scan_done = false;
    is_connecting = false;
    uint32_t duration = 0;
    esp_ble_gap_start_scanning(duration);
}

static void esp_gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    uint8_t *adv_name = NULL;
    uint8_t adv_name_len = 0;
    switch (event)
    {
    // triggered after call to esp_ble_gap_set_scan_params() in ble_connect()
    case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
    {
        // 0 means scan permanently
        start_scan();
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

    // Triggered for each BLE device advertising
    case ESP_GAP_BLE_SCAN_RESULT_EVT:
    {
        esp_ble_gap_cb_param_t *scan_result = (esp_ble_gap_cb_param_t *)param;
        switch (scan_result->scan_rst.search_evt)
        {
        case ESP_GAP_SEARCH_INQ_RES_EVT:
        {
            adv_name = esp_ble_resolve_adv_data_by_type(scan_result->scan_rst.ble_adv,
                                                        scan_result->scan_rst.adv_data_len + scan_result->scan_rst.scan_rsp_len,
                                                        ESP_BLE_AD_TYPE_NAME_CMPL,
                                                        &adv_name_len);
            char tmp_adv_name[100];
            memcpy(tmp_adv_name, adv_name, adv_name_len);
            tmp_adv_name[adv_name_len + 1] = '\0';
            // int tmp_adv_name_len = strlen(tmp_adv_name);

#if LOG_VERBOSE
            if (adv_name_len > 0)
            {
                ESP_LOGI(TAG, "Scan result, device " ESP_BD_ADDR_STR ", name (%s), name len %u", ESP_BD_ADDR_HEX(scan_result->scan_rst.bda), tmp_adv_name, tmp_adv_name_len);
                ESP_LOG_BUFFER_CHAR(TAG, adv_name, adv_name_len);
            }
#endif
            if (is_connecting)
            {
                break;
            }

            bool conn_device_de1 = false;
            bool conn_device_decent_scale = false;
            if (de1_machine_lock(1000, "de1_ble-1"))
            {
                conn_device_de1 = de1_get_is_ble_connected();
                de1_machine_unlock();
            }
            if (scale_lock(1000, "ble"))
            {
                conn_device_decent_scale = scale_get_is_ble_connected();
                scale_unlock();
            }

            // Check if scale connection is enabled
            bool connect_to_scale = true; // Default to enabled
            if (de1_machine_lock(1000, "ble-scale-check"))
            {
                connect_to_scale = de1_get_is_connect_to_scale();
                de1_machine_unlock();
            }

            if (!connect_to_scale)
            {
                conn_device_decent_scale = true;
            }
            if (conn_device_de1 && conn_device_decent_scale && !stop_scan_done)
            {
                esp_ble_gap_stop_scanning();
                stop_scan_done = true;

                ESP_LOGI(TAG, "all devices are connected");
                break;
            }
            if (adv_name != NULL)
            {
                int remote_device_name_de1_len = strlen(remote_device_name_de1);
                int remote_device_name_decent_scale_len = strlen(remote_device_name_decent_scale);

                // For some unknown reason the DE1 device name reported in adv_name has length 4.
                // Therefore only compare up to the shortest length of both operands
                int de1_name_len = min_int(remote_device_name_de1_len, adv_name_len);
                int ds_name_len = min_int(remote_device_name_decent_scale_len, adv_name_len);

                if (strncmp(tmp_adv_name, remote_device_name_de1, de1_name_len) == 0)
                {
                    // Note: If there are multiple devices with the same device name, the device may connect to an unintended one.
                    // It is recommended to change the default device name to ensure it is unique.
                    if (de1_machine_lock(1000, "ble-5"))
                    {
                        if (!de1_get_is_ble_connected())
                        {
                            ESP_LOGI(TAG, "Device found (%s)", remote_device_name_de1);
                            // de1_set_is_ble_connected(true);
                            ESP_LOGI(TAG, "  Connect to the remote device");
                            // esp_ble_gap_stop_scanning();
                            esp_ble_gatt_creat_conn_params_t creat_conn_params = {0};
                            memcpy(&creat_conn_params.remote_bda, scan_result->scan_rst.bda, ESP_BD_ADDR_LEN);
                            creat_conn_params.remote_addr_type = scan_result->scan_rst.ble_addr_type;
                            creat_conn_params.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
                            creat_conn_params.is_direct = true;
                            creat_conn_params.is_aux = false;
                            creat_conn_params.phy_mask = 0x0;
                            esp_ble_gattc_enh_open(gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
                                                   &creat_conn_params);
                            is_connecting = true;
                        }
                        de1_machine_unlock();
                    }
                }

                if (connect_to_scale && strncmp(tmp_adv_name, remote_device_name_decent_scale, ds_name_len) == 0)
                {
                    // Note: If there are multiple devices with the same device name, the device may connect to an unintended one.
                    // It is recommended to change the default device name to ensure it is unique.
                    if (de1_machine_lock(1000, "ble-5"))
                    {
                        // Don't connect to scale of not yet connected to machine
                        if (!de1_get_is_ble_connected())
                        {
                            ESP_LOGI(TAG, "Not yet connected to machine, skip connecting to scale");
                            de1_machine_unlock();
                            break;
                        }
                        de1_machine_unlock();
                    }

                    if (scale_lock(1000, "ble-5"))
                    {
                        if (!scale_get_is_ble_connected())
                        {
                            ESP_LOGI(TAG, "Device found %s", remote_device_name_decent_scale);
                            // de1_set_is_ble_connected(true);
                            ESP_LOGI(TAG, "  Connect to the remote device");
                            // esp_ble_gap_stop_scanning();
                            esp_ble_gatt_creat_conn_params_t creat_conn_params = {0};
                            memcpy(&creat_conn_params.remote_bda, scan_result->scan_rst.bda, ESP_BD_ADDR_LEN);
                            creat_conn_params.remote_addr_type = scan_result->scan_rst.ble_addr_type;
                            creat_conn_params.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
                            creat_conn_params.is_direct = true;
                            creat_conn_params.is_aux = false;
                            creat_conn_params.phy_mask = 0x0;
                            esp_ble_gattc_enh_open(gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if,
                                                   &creat_conn_params);
                            is_connecting = true;
                        }
                        scale_unlock();
                    }
                }
            }
            break;
        }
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
        stop_scan_done = true;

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

static void esp_gattc_cb(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param)
{
    // ESP_LOGD(TAG, "esp_gattc_cb(): EVT %d, gattc if %d, app_id %d", event, gattc_if, param->reg.app_id);

    /* If event is register event, store the gattc_if for each profile */
    if (event == ESP_GATTC_REG_EVT)
    {
        if (param->reg.status == ESP_GATT_OK)
        {
            // Store the gattc_if in your profile table
            if (param->reg.app_id == PROFILE_DE1_APP_ID)
            {
                gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if = gattc_if;
                ESP_LOGI(TAG, "DE1 profile registered, gattc_if %d", gattc_if);
            }
            else if (param->reg.app_id == PROFILE_DECENT_SCALE_APP_ID)
            {
                gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID].gattc_if = gattc_if;
                ESP_LOGI(TAG, "Scale profile registered, gattc_if %d", gattc_if);
            }
        }
        // if (param->reg.status == ESP_GATT_OK)
        // {
        //     gl_profile_tab[param->reg.app_id].gattc_if = gattc_if;
        // }
        else
        {
            ESP_LOGI(TAG, "esp_gattc_cb(): Reg app failed, app_id %04x, status %d",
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
            // ESP_LOGI(TAG, "esp_gattc_cb(): idx:%d", idx);
            if (gattc_if == ESP_GATT_IF_NONE || /* ESP_GATT_IF_NONE, not specify a certain gatt_if, need to call every profile cb function */
                gattc_if == gl_profile_tab[idx].gattc_if)
            {
                if (gl_profile_tab[idx].gattc_cb)
                {

                    // ESP_LOGI(TAG, "  - esp_gattc_cb(): idx:%d, routing to gatt_if:%d, Event: %d", idx, gl_profile_tab[idx].gattc_if, event);
                    gl_profile_tab[idx].gattc_cb(event, gattc_if, param);
                }
            }
        }
    } while (0);
}

void ble_connect(void)
{
    if (gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if != ESP_GATT_IF_NONE)
    {
        esp_err_t ret = esp_ble_gattc_open(
            gl_profile_tab[PROFILE_DE1_APP_ID].gattc_if,
            gl_profile_tab[PROFILE_DE1_APP_ID].remote_bda,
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
        ESP_LOGE(TAG, "%s gattc app register for DE1 failed, error code = %x", __func__, ret);
    }

    ret = esp_ble_gattc_app_register(PROFILE_DECENT_SCALE_APP_ID);
    if (ret)
    {
        ESP_LOGE(TAG, "%s gattc app register for Decent Scale failed, error code = %x", __func__, ret);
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

de1_charac_t *ble_find_charac_by_uuid(de1_charac_t *characs, int characs_len, uint16_t uuid)
{
    for (size_t i = 0; i < characs_len; i++)
    {
        if (characs[i].uuid == uuid)
        {
            return &characs[i];
        }
    }
    return NULL; // Not found
}

de1_charac_t *ble_find_charac_by_handle(de1_charac_t *characs, int characs_len, uint16_t handle)
{
    for (size_t i = 0; i < characs_len; i++)
    {
        if (characs[i].handle == handle)
        {
            return &characs[i];
        }
    }
    return NULL; // Not found
}

// esp_err_t get_charac_handle(de1_charac_t *characs, int characs_len, uint16_t uuid, uint16_t *handle)
// {
//     de1_charac_t *charac = ble_find_charac_by_uuid(characs, characs_len, uuid);
//     if (!charac)
//     {
//         return ESP_FAIL;
//     }
//     *handle = charac->handle;
//     return ESP_OK;
// }

esp_err_t get_char_handle(esp_gattc_char_elem_t *characs, int len, uint16_t charac_uuid16, uint16_t *charac_handle)
{
    for (int i = 0; i < len; i++)
    {
        if (characs[i].uuid.uuid.uuid16 == charac_uuid16)
        {
            *charac_handle = characs[i].char_handle;
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

void uuid128_to_string(const uint8_t *uuid128, char *str_buf, size_t buf_size)
{
    // UUID128 format: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
    // ESP-IDF stores UUID128 in little-endian format
    snprintf(str_buf, buf_size,
             "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             uuid128[15], uuid128[14], uuid128[13], uuid128[12],                      // bytes 15-12
             uuid128[11], uuid128[10],                                                // bytes 11-10
             uuid128[9], uuid128[8],                                                  // bytes 9-8
             uuid128[7], uuid128[6],                                                  // bytes 7-6
             uuid128[5], uuid128[4], uuid128[3], uuid128[2], uuid128[1], uuid128[0]); // bytes 5-0
}

bool is_bde_equal(esp_bd_addr_t addr1, esp_bd_addr_t addr2)
{
    if (memcmp(addr1, addr2, ESP_BD_ADDR_LEN) == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

esp_err_t ble_reconnect_device(ble_profile_id_t profile_id)
{
    const char *device_name = (profile_id == PROFILE_DE1_APP_ID) ? "DE1" : "Decent Scale";
    ESP_LOGI(TAG, "Attempting to reconnect to %s...", device_name);

    // Validate profile ID
    if (profile_id >= PROFILE_NUM)
    {
        ESP_LOGE(TAG, "Invalid profile ID: %d", profile_id);
        return ESP_ERR_INVALID_ARG;
    }

    // Check if we have a previously discovered device
    esp_bd_addr_t zero_addr = {0};
    if (memcmp(gl_profile_tab[profile_id].remote_bda, zero_addr, ESP_BD_ADDR_LEN) == 0)
    {
        ESP_LOGE(TAG, "No previously discovered %s device found. Cannot reconnect.", device_name);
        return ESP_ERR_NOT_FOUND;
    }

    // Device-specific connection state checks
    bool is_connected = false;
    bool lock_acquired = false;

    if (profile_id == PROFILE_DE1_APP_ID)
    {
        if (de1_machine_lock(1000, "ble_reconnect-1"))
        {
            is_connected = de1_get_is_ble_connected();
            de1_machine_unlock();
            lock_acquired = true;
        }
    }
    else if (profile_id == PROFILE_DECENT_SCALE_APP_ID)
    {
        if (scale_lock(1000, "ble_reconnect-1"))
        {
            is_connected = scale_get_is_ble_connected();
            scale_unlock();
            lock_acquired = true;
        }
    }

    if (!lock_acquired)
    {
        ESP_LOGE(TAG, "Failed to acquire %s mutex for reconnect", device_name);
        return ESP_ERR_TIMEOUT;
    }

    if (is_connected)
    {
        ESP_LOGW(TAG, "%s is already connected", device_name);
        return ESP_OK;
    }

    // Check if BLE is already connecting
    if (ble_lock(1000, "ble_reconnect-2"))
    {
        if (is_ble_connecting())
        {
            ESP_LOGW(TAG, "BLE connection already in progress");
            ble_unlock();
            return ESP_ERR_INVALID_STATE;
        }
        ble_unlock();
    }
    else
    {
        ESP_LOGE(TAG, "Failed to acquire BLE mutex for reconnect");
        return ESP_ERR_TIMEOUT;
    }

    // Check if GATT interface is available
    if (gl_profile_tab[profile_id].gattc_if == ESP_GATT_IF_NONE)
    {
        ESP_LOGE(TAG, "%s GATT interface not available. BLE stack may not be initialized.", device_name);
        return ESP_ERR_INVALID_STATE;
    }

    // Reset service discovery state for fresh discovery
    if (profile_id == PROFILE_DE1_APP_ID)
    {
        set_de1_service_discovered(false);
        // Clear DE1 characteristic handles
        for (int i = 0; i < 12; i++) // DE1_CHARAC_NUM = 12
        {
            gl_profile_tab[profile_id].characs[i].handle = 0;
        }
    }
    else if (profile_id == PROFILE_DECENT_SCALE_APP_ID)
    {
        set_decent_scale_service_discovered(false);
        // Clear scale characteristic handles
        for (int i = 0; i < 2; i++) // DECENT_SCALE_CHARAC_NUM = 2
        {
            gl_profile_tab[profile_id].characs[i].handle = 0;
        }
    }

    // Attempt direct connection using stored BDA
    ESP_LOGI(TAG, "Connecting to %s at " ESP_BD_ADDR_STR, device_name,
             ESP_BD_ADDR_HEX(gl_profile_tab[profile_id].remote_bda));

    esp_ble_gatt_creat_conn_params_t creat_conn_params = {0};
    memcpy(&creat_conn_params.remote_bda, gl_profile_tab[profile_id].remote_bda, ESP_BD_ADDR_LEN);
    creat_conn_params.remote_addr_type = BLE_ADDR_TYPE_PUBLIC;
    creat_conn_params.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
    creat_conn_params.is_direct = true;
    creat_conn_params.is_aux = false;
    creat_conn_params.phy_mask = 0x0;

    esp_err_t ret = esp_ble_gattc_enh_open(gl_profile_tab[profile_id].gattc_if, &creat_conn_params);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initiate %s reconnection: %s", device_name, esp_err_to_name(ret));
        return ret;
    }

    // Set connecting state
    if (ble_lock(1000, "ble_reconnect-3"))
    {
        set_is_ble_connecting(true);
        ble_unlock();
    }

    ESP_LOGI(TAG, "%s reconnection request sent successfully", device_name);
    return ESP_OK;
}
