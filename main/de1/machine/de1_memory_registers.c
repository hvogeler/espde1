#include "de1_memory_registers.h"
#include "../de1_ble.h"
#include "global_constants.h"
#include "freertos/FreeRTOS.h"

static char *TAG = "de1_memory_registers";

/**
 * @brief print hex string of bytes of message
 * @param frame Pointer to byte array
 * @param buf Buffer with length of byte array * 3 = 9 * 3 = 27 bytes
 */
static void mrs_print_hex(uint8_t *bytes, char *buf)
{
    char *template = "%02X %02X %02X %02X %02X %02X %02X %02X %02X";
    snprintf(buf, 250, template,
             bytes[0],
             bytes[1],
             bytes[2],
             bytes[3],
             bytes[4],
             bytes[5],
             bytes[6],
             bytes[7],
             bytes[8]);
}

/**
 * @brief Read from DE1 memory register
 *
 * Send 0x00 0x80 3848 padded to 16 bytes with 00 to A005.
 * Result will be available in ble ESP_GATTC_READ_CHAR_EVT in gattc_profile_event_handler() in ble.c
 * @param mem_cmd Pointer to a 2 byte memory command like 0x3848 for setting flush timeout
 */
void de1_read_memory(const uint8_t *p_mem_cmd)
{
    ESP_LOGI(TAG, "Read Memory - Sending memory position %02X %02X to DE1", p_mem_cmd[0], p_mem_cmd[1]);
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_MEMORY_READ);
    if (charac == NULL)
    {
        ESP_LOGE(TAG, "memory_read characteristic not found");
        return;
    }

    // uint8_t mem_cmd[] = {0x00, 0x80, 0x00, 0x0C, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    // uint8_t mem_cmd[] = {0x00, 0x80, 0x38, 0x48, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t mem_cmd[20] = {0};
    *(mem_cmd + 0) = 0x00;
    *(mem_cmd + 1) = 0x80;
    *(mem_cmd + 2) = p_mem_cmd[0];
    *(mem_cmd + 3) = p_mem_cmd[1];

    char buf[30] = {0};
    mrs_print_hex(mem_cmd, buf);
    ESP_LOGI(TAG, "   %s", buf);

#if ENABLE_BLE_CONNECT
    if (ble_lock(1000, "de1_memory_registers-1"))
    {
        ble_de1_write_char((uint8_t *)mem_cmd, 20, charac->handle);
        vTaskDelay(pdMS_TO_TICKS(100));
        ble_de1_read_char(charac);
        ble_unlock();
    }
#endif
}

/**
 * @brief Write to DE1 memory register
 *
 * WriteToMMR 0x04 0x80 3848 payload: 32 00 ... 00 (16 bytes)
 * @param mem_cmd Pointer to a 2 byte memory command like 0x3848 for setting flush timeout
 * @param value A byte to write. Docs say that payload is 4 bytes, but I only see 1 byte in the logs
 */
void de1_write_memory(const uint8_t *p_mem_cmd, uint8_t value)
{
    ESP_LOGI(TAG, "Write Memory - Sending memory position %02X %02X to DE1", p_mem_cmd[0], p_mem_cmd[1]);
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_MEMORY_WRITE);
    if (charac == NULL)
    {
        ESP_LOGE(TAG, "memory_read characteristic not found");
        return;
    }

    // TODO: use information from parameter mem_pos!!! This is just a test
    // WriteToMMR 0x04 0x80 3848 payload: 32 00 ... 00 (16 bytes)
    // set flush to 3 seconds
    // uint8_t mem_cmd[] = {0x04, 0x80, 0x38, 0x48, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t mem_cmd[20] = {0};

    *(mem_cmd + 0) = 0x04;
    *(mem_cmd + 1) = 0x80;
    *(mem_cmd + 2) = p_mem_cmd[0];
    *(mem_cmd + 3) = p_mem_cmd[1];
    *(mem_cmd + 4) = value;

    char buf[30] = {0};
    mrs_print_hex(mem_cmd, buf);
    ESP_LOGI(TAG, "   %s", buf);

#if ENABLE_BLE_CONNECT
    if (ble_lock(1000, "de1_memory_registers-2"))
    {
        ble_de1_write_char((uint8_t *)mem_cmd, 20, charac->handle);
        ble_unlock();
    }

#endif
}
