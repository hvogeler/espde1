#include "de1_shot_frame.h"
#include "../ble.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"
#include "global_constants.h"
#include <math.h>

static char *TAG = "de1_shot_frame";

extern struct gattc_profile_inst gl_profile_tab[];

// FLAG_T_MIX_TEMP, FLAG_INTERPOLATE and FLAG_IGNORE_LIMIT always 0 (false)
uint8_t makeFlag(profile_step_t *step)
{
    uint8_t flag = 0;
    if (step->pump == pump_flow)
    {
        flag |= FLAG_CTRLF;
    }

    if (step->exit != NULL)
    {
        // exit early
        flag |= FLAG_DO_COMPARE;
        if (step->exit->condition == exit_cond_over)
        {
            flag |= FLAG_DC_GT;
        }
        if (step->exit->type == exit_type_flow)
        {
            flag |= FLAG_DC_COMPF;
        }
    }

    if (step->sensor == sensor_water)
    {
        flag |= FLAG_T_MIX_TEMP;
    }

    if (step->transition == transition_smooth)
    {
        flag |= FLAG_INTERPOLATE;
    }

    flag |= FLAG_IGNORE_LIMIT;

    return flag;
}

de1_shot_frame_t makeNullFrame(uint8_t frame_number)
{
    de1_shot_frame_t null_frame = {
        .frame_flag = 0,
        .frame_len = 0,
        .frame_to_write = frame_number,
        .max_vol = 0,
        .set_val = 0,
        .temp = 0,
        .trigger_val = 0,
    };
    return null_frame;
}

// Fill a new de1_shot_frame_t. Pass in a pointer to an allocated shot frame struct
void de1_shot_frame_new(de1_shot_frame_t *frame, uint8_t frame_number, profile_step_t *step)
{
    frame->frame_to_write = frame_number;
    frame->frame_flag = makeFlag(step);

    if (frame->frame_flag & FLAG_CTRLF)
    {
        frame->set_val = step->flow * 16;
    }
    else
    {
        frame->set_val = step->pressure * 16;
    }

    frame->temp = step->temperature * 2;

    uint8_t duration = 0;
    esp_err_t ret = encode817(step->seconds, &duration);
    if (ret == ESP_OK)
    {
        frame->frame_len = duration;
    }
    else
    {
        frame->frame_len = 0;
    }

    frame->trigger_val = 0;
    if (step->exit != NULL)
    {
        frame->trigger_val = step->exit->value * 16;
    }

    frame->max_vol = 0;
    if (step->volume > 0)
    {
        frame->max_vol = step->volume;
    }
}

void de1_send_shot_frame(de1_shot_frame_t *frame)
{
    char *frame_log = de1_shot_frame_print(frame);
    ESP_LOGI(TAG, "Sending shot frame %s to DE1", frame_log);
    heap_caps_free(frame_log);

    if (ENABLE_BLE_CONNECT)
    {
        de1_ble_write_char((uint8_t *)&frame, sizeof(de1_shot_frame_t), gl_profile_tab[PROFILE_A_APP_ID].shot_frame_char_handle);
    }
}

char *de1_shot_frame_print(de1_shot_frame_t *frame)
{
    char *buf = heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM);
    char *template = "{\n"
                     "   frame      : %d \n"
                     "   flag       : 0x%02X - %3d \n"
                     "   set_val    : %3d - %.1f \n"
                     "   temp       : %3d - %.1f \n"
                     "   duration   : %3d - %.1f\n"
                     "   trigger_val: %3d - %.1f \n"
                     "   max_vol    : %3d - %3d \n"
                     "}\n";
    snprintf(buf, 250, template,
             frame->frame_to_write,
             frame->frame_flag, frame->frame_flag,
             frame->set_val, (double)frame->set_val / 16,
             frame->temp, (double)frame->temp / 2,
             frame->frame_len, decode817(frame->frame_len),
             frame->trigger_val, (double)frame->trigger_val / 16,
             frame->max_vol, frame->max_vol);
    return buf;
}

uint8_t get_frame_to_write(de1_shot_frame_t *self)
{
    return self->frame_to_write;
}

void set_frame_to_write(de1_shot_frame_t *self, uint8_t v)
{
    self->frame_to_write = v;
}

void set_frame_flag(de1_shot_frame_t *self, uint8_t flag)
{
    self->frame_flag |= flag;
}

double get_set_val(de1_shot_frame_t *self)
{
    return self->set_val / 16;
}

void set_set_val(de1_shot_frame_t *self, double v)
{
    self->set_val = round(v * 16);
}

double get_temp(de1_shot_frame_t *self)
{
    return self->temp / 2;
}

void set_temp(de1_shot_frame_t *self, double v)
{
    self->temp = round(v * 2);
}

// TODO: finish getters and setters. contine with frame_len
