#pragma once
#include <stdbool.h>

enum unit_t
{
    GRAM,
    OUNCE,
};

void de1_connect(void);
void de1_disconnect(void);

// void scale_tare();
// void scale_led_on_gram();
// void scale_led_on_ounce();
// void scale_led_off();
// void scale_power_off();
// void scale_timer_on();
// void scale_timer_off();
// void scale_timer_reset();
// int16_t get_weight10();
// void set_unit(enum unit_t unit);

void de1_set_connected(bool isConnected);
bool de1_is_connected(void);
// bool de1_lock(int timeout_ms);
// void de1_unlock();
