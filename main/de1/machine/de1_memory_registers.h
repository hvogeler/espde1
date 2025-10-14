#pragma once
#include "esp_err.h"
#include "esp_log.h"

#ifdef __cplusplus
extern "C"
{
#endif

// 0x0480 3848      4  : RW Flush timeout in seconds * 10
static const uint8_t MRS_FLUSH_TIMEOUT[] = {0x38, 0x48};
// 0x0080 3828      4  : RW Target steam flow rate * 100. Valid range 0.6 - 0.8
static const uint8_t MRS_STEAM_FLOW[] = {0x38, 0x28};
// 0x0080 380C      4  : RW Tank water threshold.
static const uint8_t MRS_WATER_THRESHOLD[] = {0x38, 0x0C};
// 0x0080 3808      4  : RW Fan threshold.
static const uint8_t MRS_FAN_TEMP_THRESHOLD[] = {0x38, 0x08};

void de1_write_memory(const uint8_t *mem_cmd, uint8_t value);
void de1_read_memory(const uint8_t *p_mem_cmd);

#ifdef __cplusplus
}
#endif
