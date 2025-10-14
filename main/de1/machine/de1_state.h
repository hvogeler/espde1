#pragma once
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define DE1_STATE_CHAR_UUID 0xA002

    // #define DE1_STATE_SLEEP (0x00)
    // #define DE1_STATE_GOING_TO_SLEEP (0x01)
    // #define DE1_STATE_IDLE (0x02)
    // #define DE1_STATE_BUSY (0x03)
    // #define DE1_STATE_ESPRESSO (0x04)
    // #define DE1_STATE_STEAM (0x05)
    // #define DE1_STATE_HOT_WATER (0x06)
    // #define DE1_STATE_SHORT_CAL (0x07)
    // #define DE1_STATE_SELF_TEST (0x08)
    // #define DE1_STATE_LONG_CAL (0x09)
    // #define DE1_STATE_DESCALE (0x0A)
    // #define DE1_STATE_FATAL_ERROR (0x0B)
    // #define DE1_STATE_INIT (0x0C)
    // #define DE1_STATE_NO_REQUEST (0x0D)
    // #define DE1_STATE_SKIP_TO_NEXT (0x0E)
    // #define DE1_STATE_HOT_WATER_RINSE (0x0F)
    // #define DE1_STATE_STEAM_RINSE (0x10)
    // #define DE1_STATE_REFILL (0x11)
    // #define DE1_STATE_CLEAN (0x12)
    // #define DE1_STATE_IN_BOOT_LOADER (0x13)
    // #define DE1_STATE_AIR_PURGE (0x14)

    typedef enum
    {
        DE1_STATE_SLEEP = (0x00),
        DE1_STATE_GOING_TO_SLEEP = (0x01),
        DE1_STATE_IDLE = (0x02),
        DE1_STATE_BUSY = (0x03),
        DE1_STATE_ESPRESSO = (0x04),
        DE1_STATE_STEAM = (0x05),
        DE1_STATE_HOT_WATER = (0x06),
        DE1_STATE_SHORT_CAL = (0x07),
        DE1_STATE_SELF_TEST = (0x08),
        DE1_STATE_LONG_CAL = (0x09),
        DE1_STATE_DESCALE = (0x0A),
        DE1_STATE_FATAL_ERROR = (0x0B),
        DE1_STATE_INIT = (0x0C),
        DE1_STATE_NO_REQUEST = (0x0D),
        DE1_STATE_SKIP_TO_NEXT = (0x0E),
        DE1_STATE_HOT_WATER_RINSE = (0x0F),
        DE1_STATE_STEAM_RINSE = (0x10),
        DE1_STATE_REFILL = (0x11),
        DE1_STATE_CLEAN = (0x12),
        DE1_STATE_IN_BOOT_LOADER = (0x13),
        DE1_STATE_AIR_PURGE = (0x14),
    } de1_state_t;

    typedef enum
    {
        DE1_SUBSTATE_READY = 0x00,
        DE1_SUBSTATE_HEATING = 0x01,
        DE1_SUBSTATE_FINAL_HEATING = 0x02,
        DE1_SUBSTATE_STABILISING = 0x03,
        DE1_SUBSTATE_PREINFUSION = 0x04,
        DE1_SUBSTATE_POURING = 0x05,
        DE1_SUBSTATE_ENDING = 0x06,
        DE1_SUBSTATE_REFILL = 0x11,
    } de1_substate_t;

    void de1_set_state(de1_state_t state);
    char *de1_state_to_string(de1_state_t state);
    char *de1_substate_to_string(de1_substate_t substate);

#ifdef __cplusplus
}
#endif
