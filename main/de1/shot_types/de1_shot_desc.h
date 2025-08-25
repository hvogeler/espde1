#pragma once
#include <stdint.h>
#include "../profile_content.h"

// BLE UUID: 0xA00F

typedef struct __attribute__((packed))
{
    uint8_t shot_desc_header_v;     // always 1
    uint8_t shot_desc_no_frames; 
    uint8_t shot_desc_no_preinfuse_frames;
    uint8_t shot_desc_min_pressure; // v = v / 16
    uint8_t shot_desc_max_flow;     // v = v / 16
} de1_shot_desc_t;

void de1_send_shot_desc(de1_shot_desc_t *shot_desc);
char *de1_shot_desc_print(de1_shot_desc_t *shot_desc);
