#pragma once
#include "../ble.h"

#define DECENT_SCALE_CHARAC_SET 0x36F5
#define DECENT_SCALE_CHARAC_NOTIFY 0xFFF4
#define DECENT_SCALE_CHARAC_NUM 2

static de1_charac_t ds_characs[] = {
    {DECENT_SCALE_CHARAC_SET, 0, "set"},
    {DECENT_SCALE_CHARAC_NOTIFY, 0, "notify"},
};
