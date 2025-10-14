#include "navi.hpp"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "navi_wrapper.h"

extern "C" lv_obj_t **navi_get_screen_header_labels()
{
    return Navi::getInstance().get_screen_header_labels();
}