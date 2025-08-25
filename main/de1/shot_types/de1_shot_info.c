#include "de1_shot_info.h"
#include "../ble.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"
#include "global_constants.h"
#include <math.h>

static char *TAG = "de1_shot_info";

static double decode_timer(uint16_t v)
{
    double t = round(100 * (double)v / (HERZ * 2));
    return t;
}

static uint16_t encode_timer(double v)
{
    uint16_t t = v * HERZ * 2 / 100;
    return t;
}

double decode_head_temp(de1_shot_info_t *shot)
{
    return shot->head_temp_1 * 1.0 + shot->head_temp_2 * 1.0 / 256.0 + shot->head_temp_3 * 1.0 / 65536.0;
}

char *de1_shot_info_print(de1_shot_info_t *shot_info)
{
    char *buf = heap_caps_calloc(3000, sizeof(char), MALLOC_CAP_SPIRAM);
    char *template = "{\n"
                     "   timer              : %4d - %.1f\n"
                     "   group_pressure     : %4d - %.1f \n"
                     "   group_flow         : %4d - %.1f \n"
                     "   mix_temp           : %4d - %.1f \n"
                     "   head_temp_1        : %4d \n"
                     "   head_temp_2        : %4d \n"
                     "   head_temp_3        : %4d \n"
                     "   set_mix_temp       : %4d - %.1f \n"
                     "   set_head_temp      : %4d - %.1f \n"
                     "   set_group_pressure : %4d - %.1f \n"
                     "   set_group_flow     : %4d - %.1f \n"
                     "   frame_number       : %4d \n"
                     "   steam_temp         : %4d \n"
                     "}\n";
    snprintf(buf, 3000, template,
             shot_info->timer, decode_timer(shot_info->timer),
             shot_info->group_pressure, (double)shot_info->group_pressure / 4096,
             shot_info->group_flow, (double)shot_info->group_pressure / 4096,
             shot_info->mix_temp, (double)shot_info->mix_temp / 256,
             shot_info->head_temp_1,
             shot_info->head_temp_2,
             shot_info->head_temp_3,
             shot_info->set_mix_temp, (double)shot_info->set_mix_temp / 256,
             shot_info->set_head_temp, (double)shot_info->set_head_temp / 256,
             shot_info->set_group_pressure, shot_info->set_group_pressure / 16,
             shot_info->set_group_flow, shot_info->set_group_flow / 16,
             shot_info->frame_number,
             shot_info->steam_temp);
    return buf;
}
