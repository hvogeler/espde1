#include "de1_shot_desc.h"

extern "C"
{
#include "../de1_ble.h"
}

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"
#include "global_constants.h"
#include <math.h>

static char *TAG = "de1_shot_desc";

extern struct gattc_profile_inst gl_profile_tab[];

void de1_send_shot_desc(de1_shot_desc_t *desc)
{
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_SHOT_DESC);
    if (charac == NULL)
    {
        ESP_LOGE(TAG, "shot_desc characteristic not found");
        return;
    }
    char *log = de1_shot_desc_print(desc);
    ESP_LOGI(TAG, "Sending shot description %s to DE1", log);
    heap_caps_free(log);

#if ENABLE_BLE_CONNECT
    if (ble_lock(1000, "de1_shot_desc-1"))
    {
        ble_de1_write_char((uint8_t *)desc, sizeof(de1_shot_desc_t), charac->handle);
        ble_unlock();
    }

#endif
}

char *de1_shot_desc_print(de1_shot_desc_t *desc)
{
    char *buf = static_cast<char *>(heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM));
    char *format_template = "{\n"
                            "   frame count     : %3d \n"
                            "   preinfuse frames: %3d \n"
                            "   min pressure    : %3d - %.1f \n"
                            "   max flow        : %3d - %.1f \n"
                            "}\n";
    snprintf(buf, 250, format_template,
             desc->no_frames,
             desc->no_preinfuse_frames,
             desc->min_pressure, shot_desc_get_min_pressure(desc),
             desc->max_flow, shot_desc_get_max_flow(desc));
    return buf;
}

void shot_desc_init(de1_shot_desc_t *shot_desc)
{
    shot_desc->header_v = 1;
    shot_desc->no_frames = 0;
    shot_desc->no_preinfuse_frames = 1;
    shot_desc->min_pressure = 0;
    shot_desc->max_flow = 0;
}

uint8_t shot_desc_get_frame_count(de1_shot_desc_t *self)
{
    return self->no_frames;
}

void shot_desc_set_frame_count(de1_shot_desc_t *self, uint8_t v)
{
    self->no_frames = v;
}

uint8_t shot_desc_get_preinfuse_frame_count(de1_shot_desc_t *self)
{
    return self->no_preinfuse_frames;
}

void shot_desc_set_preinfuse_frame_count(de1_shot_desc_t *self, uint8_t v)
{
    self->no_preinfuse_frames = v;
}

double shot_desc_get_min_pressure(de1_shot_desc_t *self)
{
    return self->min_pressure / 16;
}

void shot_desc_set_min_pressure(de1_shot_desc_t *self, double v)
{
    self->min_pressure = round(v * 16);
}

double shot_desc_get_max_flow(de1_shot_desc_t *self)
{
    return self->max_flow / 16;
}

void shot_desc_set_max_flow(de1_shot_desc_t *self, double v)
{
    self->max_flow = round(v * 16);
}
