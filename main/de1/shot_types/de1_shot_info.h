#pragma once
#include <stdint.h>
#include "../profile_content.h"

typedef struct __attribute__((packed))
{
    uint16_t timer;          // v => Math.round(100 * (v / (herz * 2))), herz = 50
    uint16_t group_pressure; // v => v / 4096
    uint16_t group_flow;     // v => v / 4096
    uint16_t mix_temp;       // v => v / 256
    uint8_t head_temp_1;
    uint8_t head_temp_2;
    uint8_t head_temp_3;
    uint16_t set_mix_temp;      // v => v / 256
    uint16_t set_head_temp;     // v => v / 256
    uint8_t set_group_pressure; // v = v / 16
    uint8_t set_group_flow;     // v = v / 16
    uint8_t frame_number;
    uint8_t steam_temp;
} de1_shot_info_t;

// void de1_shot_frame_new(de1_shot_frame_t *frame, uint8_t frame_number, profile_step_t *step);
// void de1_send_shot_frame(de1_shot_frame_t *frame);
// TODO: Prefix all public functions with si_
char *de1_shot_info_print(de1_shot_info_t *);
double si_get_head_temp(de1_shot_info_t *shot);
void si_set_head_temp(de1_shot_info_t *shot, double temp);
double si_get_timer(de1_shot_info_t *shot);
void si_set_timer(de1_shot_info_t *shot, double v);
double si_get_group_pressure(de1_shot_info_t *shot);
void si_set_group_pressure(de1_shot_info_t *shot, double v);
double si_get_group_flow(de1_shot_info_t *shot);
void si_set_group_flow(de1_shot_info_t *shot, double v);
double si_get_mix_temp(de1_shot_info_t *shot);
void si_set_mix_temp(de1_shot_info_t *shot, double v);
double si_get_set_mix_temp(de1_shot_info_t *shot);
void si_set_set_mix_temp(de1_shot_info_t *shot, double v);
double si_get_set_head_temp(de1_shot_info_t *shot);
void si_set_set_head_temp(de1_shot_info_t *shot, double v);
double si_get_set_group_pressure(de1_shot_info_t *shot);
void si_set_set_group_pressure(de1_shot_info_t *shot, double v);
double si_get_set_group_flow(de1_shot_info_t *shot);
void si_set_set_group_flow(de1_shot_info_t *shot, double v);
uint8_t si_get_frame_number(de1_shot_info_t *shot);
void si_set_frame_number(de1_shot_info_t *shot, uint8_t frame_no);
uint8_t si_get_steam_temp(de1_shot_info_t *shot);
void si_set_steam_temp(de1_shot_info_t *shot, uint8_t temp);
