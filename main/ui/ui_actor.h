#pragma once
#include "esp_heap_caps.h"

#include "ui/components/shot_chart.h"

#ifdef __cplusplus
extern "C"
{
#endif
#include "../de1/machine/de1_state.h"
#include "../de1/shot/de1_shot_info.h"

    typedef enum
    {
        UIA_WRITE,
    } uia_op_t;

    typedef enum
    {
        UIA_HEADER_CONNECTED,
        UIA_PROFILE_PANE,
        UIA_MACHINE_STATE,
        UIA_MACHINE_PARAMETERS,
        UIA_ACTIVATE_DEFAULT_PROFILE,
        UIA_SHOT_INFO,
        UIA_SCALE_WEIGHT,
    } uia_target_t;

    typedef struct
    {
        uia_op_t operation;
        uia_target_t target;
        char *caller;
        void *data;
    } uia_cmd_t;

    typedef struct
    {
        uint8_t tank_treshold;
    } uia_machine_parameters_t;

    typedef struct
    {
        bool is_start_new_espresso;
        de1_state_t state;
        de1_substate_t substate;
        de1_shot_info_t *shot_info;
    } uia_shot_info_t;

    esp_err_t uia_init();
    char *uia_op_to_string(uia_op_t op);
    char *uia_target_to_string(uia_target_t tgt);
    char *uia_cmd_print(uia_cmd_t *cmd);

    void uia_cmd_init(uia_cmd_t *cmd, uia_op_t operation, uia_target_t target, void *data, char *caller);
    void uia_cmd_delete(uia_cmd_t *cmd);
    esp_err_t uia_send(uia_cmd_t *cmd);
    uia_cmd_t *uia_cmd_new();

#ifdef __cplusplus
}
#endif