#pragma once
#include <stdint.h>
#include "esp_err.h"

double decode817(uint8_t v);
esp_err_t encode817(double v_double, uint8_t *v_817);
