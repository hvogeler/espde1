#pragma once
#include "esp_err.h"
#include "esp_log.h"

static const uint8_t MRS_FLUSH_TIMEOUT[] = {0x38, 0x48};

void de1_write_memory(uint8_t *mem_cmd, uint8_t value);
void de1_read_memory(uint8_t *p_mem_cmd);
