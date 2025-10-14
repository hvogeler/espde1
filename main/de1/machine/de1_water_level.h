#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct __attribute__((packed))
    {
        uint16_t current_level;
        uint16_t refill_level;

    } de1_water_level_t;

    double wl_get_current_water_level(de1_water_level_t *self);
    double wl_get_refill_water_level(de1_water_level_t *self);
    esp_err_t wl_read_from_de1();

#ifdef __cplusplus
}
#endif
