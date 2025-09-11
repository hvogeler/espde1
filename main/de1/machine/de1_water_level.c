#include "de1_water_level.h"
#include "lwip/def.h"

double wl_get_current_water_level(de1_water_level_t *self)
{
    double result = ((double)ntohs(self->current_level)) / 256.0;
    return result;
}

double wl_get_refill_water_level(de1_water_level_t *self)
{
    double result = ((double)ntohs(self->refill_level)) / 256.0;
    return result;
}