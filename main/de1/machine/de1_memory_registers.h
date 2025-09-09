#pragma once
#include "esp_err.h"
#include "esp_log.h"

static const uint8_t MRS_FLUSH_TIMEOUT[] = {0x38, 0x48};
// 14 0x0080 3828      4  : RW Target steam flow rate * 100. Valid range 0.6 - 0.8
static const uint8_t MRS_STEAM_FLOW[] = {0x38, 0x28};
static const uint8_t MRS_WATER_THRESHOLD[] = {0x38, 0x0C};

void de1_write_memory(uint8_t *mem_cmd, uint8_t value);
void de1_read_memory(uint8_t *p_mem_cmd);
