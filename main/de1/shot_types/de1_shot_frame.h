#pragma once
#include <stdint.h>
#include "../profile_content.h"

typedef enum flags_enum
{
    FLAG_CTRLF = (1 << 0),        // Are we in Pressure or Flow priority mode?
    FLAG_DO_COMPARE = (1 << 1),   // Do a compare, early exit current frame if compare true
    FLAG_DC_GT = (1 << 2),        // If we are doing a compare, then 0 = less than, 1 = greater than
    FLAG_DC_COMPF = (1 << 3),     // Compare Pressure or Flow?
    FLAG_T_MIX_TEMP = (1 << 4),   // Disable shower head temperature compensation. Target Mix Temp instead
    FLAG_INTERPOLATE = (1 << 5),  // Hard jump to target value, or ramp?
    FLAG_IGNORE_LIMIT = (1 << 6), // Ignore minimum pressure and max flow settings
} flags_t;

typedef struct __attribute__((packed))
{
    uint8_t frame_to_write;
    uint8_t frame_flag;
    uint8_t set_val;     // v = v / 16: pressure or flow rate depends on Flag
    uint8_t temp;        // v = v / 2
    uint8_t frame_len;   // convertF817ToFloat
    uint8_t trigger_val; // v = v / 16
    uint16_t max_vol;    // convertBottom10OfU10P0
} de1_shot_frame_t;

void de1_shot_frame_new(de1_shot_frame_t *frame, uint8_t frame_number, profile_step_t *step);
void de1_send_shot_frame(de1_shot_frame_t *frame);
char *de1_shot_frame_print(de1_shot_frame_t *frame);
void de1_shot_frame_print_hex(de1_shot_frame_t *frame, char *buf);

de1_shot_frame_t makeNullFrame(uint8_t frame_number);
uint8_t sf_get_frame_to_write(de1_shot_frame_t *self);
void sf_set_frame_to_write(de1_shot_frame_t *self, uint8_t v);
void sf_set_frame_flag(de1_shot_frame_t *self, uint8_t flag);
double sf_get_set_val(de1_shot_frame_t *self);
void sf_set_set_val(de1_shot_frame_t *self, double v);
double sf_get_temp(de1_shot_frame_t *self);
void sf_set_temp(de1_shot_frame_t *self, double v);
double sf_get_frame_len(de1_shot_frame_t *self);
void sf_set_frame_len(de1_shot_frame_t *self, double v);
double sf_get_trigger_val(de1_shot_frame_t *self);
void sf_set_trigger_val(de1_shot_frame_t *self, double v);
void sf_set_max_vol(de1_shot_frame_t *self, uint16_t v);
uint16_t sf_get_max_vol(de1_shot_frame_t *self);