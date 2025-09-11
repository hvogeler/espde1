#pragma once
#include "../ble.h"

#define DECENT_SCALE_CHARAC_SET 0x36F5
#define DECENT_SCALE_CHARAC_NOTIFY 0xFFF4
#define DECENT_SCALE_CHARAC_NUM 2

void ble_ds_write_char(uint8_t write_data[], int len, uint16_t char_handle);
void ble_ds_read_char(de1_charac_t *charac);

extern de1_charac_t ds_characs[];

void ble_ds_connect(void);
void ble_ds_disconnect(void);