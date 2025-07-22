#pragma once
#include <stdbool.h>

typedef struct
{
    double steam_temp;
    double flush_seconds;
    double hot_water_temp;
} de1_machine_t;

bool de1_lock(int timeout_ms);
void de1_unlock();
de1_machine_t *de1_get_machine();
void de1_set_flush_seconds(double seconds);
void de1_set_hot_water_temp(double temp);
void de1_set_steam_temp(double temp);
