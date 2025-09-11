#pragma once
#include <stdbool.h>
#include "esp_err.h"

typedef struct
{
    double weight;
    bool is_ble_connected;
} ds_scale_t;

void ds_set_is_ble_connected(bool v);
bool ds_get_is_ble_connected();
bool ds_scale_lock(int timeout_ms, char *loc);
void ds_scale_unlock();
void ds_set_weight(double v);
double ds_get_weight();
