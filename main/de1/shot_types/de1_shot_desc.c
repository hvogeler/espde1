#include "de1_shot_desc.h"
#include "../ble.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"
#include "global_constants.h"

static char *TAG = "de1_shot_desc";

extern struct gattc_profile_inst gl_profile_tab[];

void de1_send_shot_desc(de1_shot_desc_t *desc)
{
    char *log = de1_shot_desc_print(desc);
    ESP_LOGI(TAG, "Sending shot description %s to DE1", log);
    heap_caps_free(log);

    if (ENABLE_BLE_CONNECT)
    {
        de1_ble_write_char((uint8_t *)&desc, sizeof(de1_shot_desc_t), gl_profile_tab[PROFILE_A_APP_ID].shot_desc_char_handle);
    }
}

char *de1_shot_desc_print(de1_shot_desc_t *desc)
{
    char *buf = heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM);
    char *template = "{\n"
                     "   frame count     : %3d \n"
                     "   preinfuse frames: %3d \n"
                     "   min pressure    : %3d - %.1f \n"
                     "   max flow        : %3d - %.1f \n"
                     "}\n";
    snprintf(buf, 250, template,
             desc->shot_desc_no_frames,
             desc->shot_desc_no_preinfuse_frames,
             desc->shot_desc_min_pressure, (double)desc->shot_desc_min_pressure / 16,
             desc->shot_desc_max_flow, (double)desc->shot_desc_max_flow / 16);
    return buf;
}
