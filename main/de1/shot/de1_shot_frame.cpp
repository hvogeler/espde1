#include "de1_shot_frame.h"

extern "C"
{
#include "../de1_ble.h"
}
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"
#include "global_constants.h"
#include <math.h>
#include "lwip/def.h"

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
        .frame_to_write = frame_number,
        .frame_flag = 0,
        .set_val = 0,
        .temp = 0,
        .frame_len = 0,
        .trigger_val = 0,
        .max_vol = 0,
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
        sf_set_set_val(frame, step->flow);
    }
    else
    {
        sf_set_set_val(frame, step->pressure);
    }

    sf_set_temp(frame, step->temperature);
    sf_set_frame_len(frame, step->seconds);

    frame->trigger_val = 0;
    if (step->exit != NULL)
    {
        sf_set_trigger_val(frame, step->exit->value);
    }

    sf_set_max_vol(frame, 0);
    if (step->volume > 0)
    {
        sf_set_max_vol(frame, step->volume);
    }
}

void de1_send_shot_frame(de1_shot_frame_t *frame)
{
    de1_charac_t *charac = ble_find_charac_by_uuid(de1_characs, DE1_CHARAC_NUM, DE1_CHARAC_SHOT_FRAME);
    if (charac == NULL)
    {
        ESP_LOGE(TAG, "shot_frame characteristic not found");
        return;
    }
    char *frame_log = de1_shot_frame_print(frame);
    ESP_LOGI(TAG, "Sending shot frame %s to DE1, char handle %d", frame_log, charac->handle);
    heap_caps_free(frame_log);

    char buf[30] = {0};
    de1_shot_frame_print_hex(frame, buf);
    ESP_LOGI(TAG, "  HEX: %s", buf);

#if ENABLE_BLE_CONNECT
    if (ble_lock(1000, "de1_shot_frame-1"))
    {
        ble_de1_write_char((uint8_t *)frame, sizeof(de1_shot_frame_t), charac->handle);
        ble_unlock();
    }

#endif
}

char *de1_shot_frame_print(de1_shot_frame_t *frame)
{
    char *buf = static_cast<char *>(heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM));
    char *format_template = "{\n"
                            "   frame      : %d \n"
                            "   flag       : 0x%02X - %3d \n"
                            "   set_val    : %3d - %.1f \n"
                            "   temp       : %3d - %.1f \n"
                            "   duration   : %3d - %.1f\n"
                            "   trigger_val: %3d - %.1f \n"
                            "   max_vol    : %3d - %3d \n"
                            "}\n";
    snprintf(buf, 250, format_template,
             frame->frame_to_write,
             frame->frame_flag, frame->frame_flag,
             frame->set_val, sf_get_set_val(frame),
             frame->temp, sf_get_temp(frame),
             frame->frame_len, sf_get_frame_len(frame),
             frame->trigger_val, sf_get_trigger_val(frame),
             frame->max_vol, sf_get_max_vol(frame));
    return buf;
}

/**
 * @brief print hex string of bytes of message
 * @param frame Pointer to de1_shot_frame_t structure
 * @param buf Buffer with length of de1_shot_frame * 3 = 8 * 3 = 24 bytes
 */
void de1_shot_frame_print_hex(de1_shot_frame_t *frame, char *buf)
{
    char *bytes = (char *)frame;
    char *format_template = "%02X %02X %02X %02X %02X %02X %02X %02X";
    snprintf(buf, 250, format_template,
             bytes[0],
             bytes[1],
             bytes[2],
             bytes[3],
             bytes[4],
             bytes[5],
             bytes[6],
             bytes[7]);
}

uint8_t sf_get_frame_to_write(de1_shot_frame_t *self)
{
    return self->frame_to_write;
}

void sf_set_frame_to_write(de1_shot_frame_t *self, uint8_t v)
{
    self->frame_to_write = v;
}

void sf_set_frame_flag(de1_shot_frame_t *self, uint8_t flag)
{
    self->frame_flag |= flag;
}

double sf_get_set_val(de1_shot_frame_t *self)
{
    return self->set_val / 16;
}

void sf_set_set_val(de1_shot_frame_t *self, double v)
{
    self->set_val = round(v * 16);
}

double sf_get_temp(de1_shot_frame_t *self)
{
    return self->temp / 2;
}

void sf_set_temp(de1_shot_frame_t *self, double v)
{
    self->temp = round(v * 2);
}

double sf_get_frame_len(de1_shot_frame_t *self)
{
    return decode817(self->frame_len);
}

void sf_set_frame_len(de1_shot_frame_t *self, double v)
{
    encode817(v, &self->frame_len);
}

double sf_get_trigger_val(de1_shot_frame_t *self)
{
    return self->trigger_val / 16;
}

void sf_set_trigger_val(de1_shot_frame_t *self, double v)
{
    self->trigger_val = round(v * 16);
}

uint16_t sf_get_max_vol(de1_shot_frame_t *self)
{
    return ntohs(self->max_vol) & 1023; // bottom 10 bits. 0x3ff = 1023 dec
}

void sf_set_max_vol(de1_shot_frame_t *self, uint16_t v)
{
    self->max_vol = htons(v | 0x400);
}
