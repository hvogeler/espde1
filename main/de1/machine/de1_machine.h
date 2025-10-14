#pragma once
#include <stdbool.h>
#include "de1_state.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    de1_state_t state;
    de1_substate_t substate;
    // double head_temp;
    double steam_flow;
    double flush_seconds;
    double hot_water_temp;
    double tank_treshold;
    double fan_temp_treshold;
    bool is_ble_connected;
    bool ble_connected_state_changed;
    bool is_connect_to_scale;
} de1_machine_t;


typedef enum
{
    STATE_CHG_NO_CHANGE,
    STATE_CHG_TO_ESPRESSO,
} de1_state_change_t;

void de1_machine_init();
bool de1_machine_lock(int timeout_ms, char *);
void de1_machine_unlock();
de1_machine_t *de1_get_machine();
void de1_set_flush_seconds(double seconds);
void de1_set_hot_water_temp(double temp);
void de1_set_steam_flow(double);
void de1_set_is_ble_connected(bool v);
bool de1_get_is_ble_connected();
bool de1_get_is_connect_to_scale();
de1_state_change_t de1_machine_set_state(de1_state_t state);
void de1_machine_set_substate(de1_substate_t substate);
esp_err_t de1_machine_get_ready();
esp_err_t get_machine_state(de1_state_t *state, de1_substate_t *substate, char *loc);
void de1_machine_sleep();
void de1_set_machine_params();

#ifdef __cplusplus
}
#endif
