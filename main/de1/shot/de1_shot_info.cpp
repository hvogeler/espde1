#include "de1_shot_info.h"

extern "C"
{
#include "../../ble.h"
}
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"
#include "global_constants.h"
#include <math.h>
#include "lwip/def.h"

static char *TAG = "de1_shot_info";

double si_get_group_pressure(de1_shot_info_t *shot)
{
    return (double)ntohs(shot->group_pressure) / 4096;
}

void si_set_group_pressure(de1_shot_info_t *shot, double v)
{
    double v1 = v < 0 ? 0 : v;
    shot->group_pressure = htons(round(v1 * 4096));
}

double si_get_group_flow(de1_shot_info_t *shot)
{
    return (double)ntohs(shot->group_flow) / 4096;
}

void si_set_group_flow(de1_shot_info_t *shot, double v)
{
    double v1 = v < 0 ? 0 : v;
    shot->group_flow = htons(round(v1 * 4096));
}

double si_get_mix_temp(de1_shot_info_t *shot)
{
    return (double)(ntohs(shot->mix_temp) / 256);
}

void si_set_mix_temp(de1_shot_info_t *shot, double v)
{
    shot->mix_temp = htons(round(v * 256));
}

double si_get_set_mix_temp(de1_shot_info_t *shot)
{
    return (double)ntohs(shot->set_mix_temp) / 256;
}

void si_set_set_mix_temp(de1_shot_info_t *shot, double v)
{
    shot->set_mix_temp = htons(round(v * 256));
}

double si_get_set_head_temp(de1_shot_info_t *shot)
{
    return (double)ntohs(shot->set_head_temp) / 256;
}

void si_set_set_head_temp(de1_shot_info_t *shot, double v)
{
    shot->set_head_temp = htons(round(v * 256));
}

double si_get_set_group_pressure(de1_shot_info_t *shot)
{
    return (double)shot->set_group_pressure / 16;
}

void si_set_set_group_pressure(de1_shot_info_t *shot, double v)
{
    shot->set_group_pressure = round(v * 16);
}

double si_get_set_group_flow(de1_shot_info_t *shot)
{
    return (double)shot->set_group_flow / 16;
}

void si_set_set_group_flow(de1_shot_info_t *shot, double v)
{
    shot->set_group_flow = round(v * 16);
}

uint8_t si_get_frame_number(de1_shot_info_t *shot)
{
    return shot->frame_number;
}

void si_set_frame_number(de1_shot_info_t *shot, uint8_t frame_no)
{
    shot->frame_number = frame_no;
}

uint8_t si_get_steam_temp(de1_shot_info_t *shot)
{
    return shot->steam_temp;
}

void si_set_steam_temp(de1_shot_info_t *shot, uint8_t temp)
{
    shot->steam_temp = temp;
}

// v is the timer value returned in shot info from the machine
// returns the timer value in seconds
double si_get_timer(de1_shot_info_t *shot)
{
    uint16_t v = ntohs(shot->timer);
    double t = round(100 * (double)v / (HERZ * 2));
    return t;
}

// v is the timer value in seconds
// returns the timer value as it is returned by the shot_info
void si_set_timer(de1_shot_info_t *shot, double v)
{
    uint16_t t = v * HERZ * 2 / 100;
    shot->timer = htons(t);
}

// take shot->head_temp_1, shot->head_temp_2, shot->head_temp_3,
// return head temp in degress celsius
double si_get_head_temp(de1_shot_info_t *shot)
{
    return shot->head_temp_1 * 1.0 + shot->head_temp_2 * 1.0 / 256.0 + shot->head_temp_3 * 1.0 / 65536.0;
}

// take temp in degrees Celsius and return head_temp_1, head_temp_2, head_temp_3
void si_set_head_temp(de1_shot_info_t *shot, double temp)
{
    // Clamp temperature to valid range (0.0 to ~255.996)
    if (temp < 0.0)
        temp = 0.0;
    if (temp > 255.0 + 255.0 / 256.0 + 255.0 / 65536.0)
    {
        temp = 255.0 + 255.0 / 256.0 + 255.0 / 65536.0;
    }

    // Extract the integer part (head_temp_1)
    shot->head_temp_1 = (uint8_t)temp;

    // Extract fractional part and scale for head_temp_2
    double remainder = temp - shot->head_temp_1;
    shot->head_temp_2 = (uint8_t)(remainder * 256.0);

    // Extract remaining fractional part and scale for head_temp_3
    remainder = remainder - (shot->head_temp_2) / 256.0;
    shot->head_temp_3 = (uint8_t)(remainder * 65536.0 + 0.5); // +0.5 for rounding
}

char *de1_shot_info_print(de1_shot_info_t *shot_info)
{
    char *buf = static_cast<char *>(heap_caps_calloc(3000, sizeof(char), MALLOC_CAP_SPIRAM));
    const char *format_template = "{\n"
                     "   timer              : %5d - %.1f\n"
                     "   group_pressure     : %5d - %.1f \n"
                     "   group_flow         : %5d - %.1f \n"
                     "   mix_temp           : %5d - %.1f \n"
                     "   head_temp_1        : %5d \n"
                     "   head_temp_2        : %5d \n"
                     "   head_temp_3        : %5d \n"
                     "   set_mix_temp       : %5d - %.1f \n"
                     "   set_head_temp      : %5d - %.1f \n"
                     "   set_group_pressure : %5d - %.1f \n"
                     "   set_group_flow     : %5d - %.1f \n"
                     "   frame_number       : %5d \n"
                     "   steam_temp         : %5d \n"
                     "}\n";
    snprintf(buf, 3000, format_template,
             shot_info->timer, si_get_timer(shot_info),
             shot_info->group_pressure, si_get_group_pressure(shot_info),
             shot_info->group_flow, si_get_group_flow(shot_info),
             shot_info->mix_temp, si_get_mix_temp(shot_info),
             shot_info->head_temp_1,
             shot_info->head_temp_2,
             shot_info->head_temp_3,
             shot_info->set_mix_temp, si_get_set_mix_temp(shot_info),
             shot_info->set_head_temp, si_get_set_head_temp(shot_info),
             shot_info->set_group_pressure, si_get_set_group_pressure(shot_info),
             shot_info->set_group_flow, si_get_set_group_flow(shot_info),
             si_get_frame_number(shot_info),
             si_get_steam_temp(shot_info));
    return buf;
}
