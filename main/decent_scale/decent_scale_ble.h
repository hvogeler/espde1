#pragma once
#include "../ble.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define DECENT_SCALE_CHARAC_SET 0x36F5
#define DECENT_SCALE_CHARAC_NOTIFY 0xFFF4
#define DECENT_SCALE_CHARAC_NUM 2

    void ble_ds_write_char(uint8_t write_data[], int len, uint16_t char_handle);
    void ble_ds_read_char(de1_charac_t *charac);

    extern de1_charac_t ds_characs[];

    void ds_ble_init();
    void ble_ds_disconnect(void);
    esp_err_t ble_ds_reconnect(void);

#ifdef __cplusplus
}
#endif
