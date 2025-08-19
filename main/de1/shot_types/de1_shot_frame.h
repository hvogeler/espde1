#pragma once
#include <stdint.h>
#include "../profile_content.h"

typedef struct __attribute__((packed))
{
    uint8_t frame_to_write;
    uint8_t frame_flag;
    uint8_t set_val;     // v = v / 16
    uint8_t temp;        // v = v / 2
    uint8_t frame_len;   // convertF817ToFloat
    uint8_t trigger_val; // v = v / 16
    uint16_t max_vol;    // convertBottom10OfU10P0
} de1_shot_frame_t;

void de1_shot_frame_new(de1_shot_frame_t *frame, uint8_t frame_number, profile_step_t *step);
void de1_send_shot_frame(de1_shot_frame_t *frame);
char *de1_shot_frame_print(de1_shot_frame_t *frame);