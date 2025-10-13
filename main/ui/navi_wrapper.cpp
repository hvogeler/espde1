#include "navi_wrapper.h"
#include "navi.hpp"

extern "C" lv_obj_t **navi_get_screen_header_labels()
{
    return Navi::getInstance().get_screen_header_labels();
}

extern "C" void navi_previous_screen()
{
    Navi::getInstance().previous_screen();
}

extern "C" void navi_next_screen()
{
    Navi::getInstance().next_screen();
}
