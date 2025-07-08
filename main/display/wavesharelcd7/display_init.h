#pragma once
#include <stdint.h>
#include "lvgl.h"
#include "esp_err.h"

void display_init(void);
// void touch_init(void);
esp_err_t lvgl_init(void);
esp_err_t lcd_bl_on(void);
esp_err_t lcd_bl_off(void);