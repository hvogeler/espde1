#pragma once
#include <stdbool.h>
#include "de1_state.h"

typedef struct
{
    de1_state_t state;
    de1_substate_t substate;
    double head_temp;
    double steam_temp;
    double flush_seconds;
    double hot_water_temp;
} de1_machine_t;

bool de1_machine_lock(int timeout_ms);
void de1_machine_unlock();
de1_machine_t *de1_get_machine();
void de1_set_flush_seconds(double seconds);
void de1_set_hot_water_temp(double temp);
void de1_set_steam_temp(double temp);
void de1_machine_set_state(uint8_t state);
void de1_machine_set_substate(uint8_t substate);
void de1_machine_set_head_temp(double temp);
