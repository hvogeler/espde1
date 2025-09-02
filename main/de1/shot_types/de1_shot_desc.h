#pragma once
#include <stdint.h>
#include "../profile_content.h"

// BLE UUID: 0xA00F

typedef struct __attribute__((packed))
{
    uint8_t header_v; // always 1
    uint8_t no_frames;
    uint8_t no_preinfuse_frames;
    uint8_t min_pressure; // v = v / 16
    uint8_t max_flow;     // v = v / 16
} de1_shot_desc_t;

void de1_send_shot_desc(de1_shot_desc_t *shot_desc);
char *de1_shot_desc_print(de1_shot_desc_t *shot_desc);
void shot_desc_init(de1_shot_desc_t *shot_desc);
uint8_t shot_desc_get_frame_count(de1_shot_desc_t *self);
void shot_desc_set_frame_count(de1_shot_desc_t *self, uint8_t v);
uint8_t shot_desc_get_preinfuse_frame_count(de1_shot_desc_t *self);
void shot_desc_set_preinfuse_frame_count(de1_shot_desc_t *self, uint8_t v);
double shot_desc_get_min_pressure(de1_shot_desc_t *self);
void shot_desc_set_min_pressure(de1_shot_desc_t *self, double v);
double shot_desc_get_max_flow(de1_shot_desc_t *self);
void shot_desc_set_max_flow(de1_shot_desc_t *self, double v);
