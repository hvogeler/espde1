#pragma once
#include "../ble.h"

#define DE1_CHARAC_STATE 0xA002
#define DE1_CHARAC_MEMORY_READ 0xA005
#define DE1_CHARAC_MEMORY_WRITE 0xA006
#define DE1_CHARAC_SHOT_INFO 0xA00D
#define DE1_CHARAC_SHOT_FRAME 0xA010
#define DE1_CHARAC_SHOT_DESC 0xA00F
#define DE1_CHARAC_SHOT_SETTINGS 0xA00B
#define DE1_CHARAC_STATE_INFO 0xA00E
#define DE1_CHARAC_WATER_LEVEL 0xA011

static de1_charac_t de1_characs[] = {
    {0xa001, 0, "versions"},
    {DE1_CHARAC_STATE, 0, "state"},
    {DE1_CHARAC_MEMORY_READ, 0, "read_from_memory"},
    {DE1_CHARAC_MEMORY_WRITE, 0, "write_to_memory"},
    {0xa009, 0, "fw_map_request"},
    {DE1_CHARAC_SHOT_SETTINGS, 0, "shot_settings"},
    {DE1_CHARAC_SHOT_INFO, 0, "shot_info"},
    {DE1_CHARAC_STATE_INFO, 0, "state_info"},
    {DE1_CHARAC_SHOT_DESC, 0, "shot_descr"},
    {DE1_CHARAC_SHOT_FRAME, 0, "shot_frame"},
    {DE1_CHARAC_WATER_LEVEL, 0, "water_level"},
    {0xa012, 0, "calibration"},
};