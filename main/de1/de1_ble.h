#pragma once
#include "../ble.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define DE1_CHARAC_STATE 0xA002
#define DE1_CHARAC_MEMORY_READ 0xA005
#define DE1_CHARAC_MEMORY_WRITE 0xA006
#define DE1_CHARAC_SHOT_INFO 0xA00D
#define DE1_CHARAC_SHOT_FRAME 0xA010
#define DE1_CHARAC_SHOT_DESC 0xA00F
#define DE1_CHARAC_SHOT_SETTINGS 0xA00B
#define DE1_CHARAC_STATE_INFO 0xA00E
#define DE1_CHARAC_WATER_LEVEL 0xA011

#define DE1_CHARAC_NUM 12

    extern de1_charac_t de1_characs[];

    // void ble_de1_connect(void);
    void ble_de1_disconnect(void);
    esp_err_t ble_de1_reconnect(void);
    void ble_de1_write_char(uint8_t write_data[], int len, uint16_t char_handle);
    void ble_de1_read_char(de1_charac_t *charac);
    void de1_ble_init();

#ifdef __cplusplus
}
#endif
