#pragma once
#include <string.h>
#include <stdbool.h>
#include "cJSON.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct
    {
        double value;
        double range;
    } profile_step_limiter_t;

    typedef enum step_exit_type
    {
        exit_type_flow,
        exit_type_pressure,
    } profile_step_exit_type_t;

    typedef enum step_exit_condition_enum
    {
        exit_cond_over,
        exit_cond_under,
    } profile_step_exit_condition_t;

    typedef enum step_pump
    {
        pump_flow,
        pump_pressure,
    } profile_step_pump_t;

    typedef enum step_sensor_enum
    {
        sensor_coffee,
        sensor_water,
    } profile_step_sensor_t;

    typedef enum step_transition_enum
    {
        transition_fast,
        transition_smooth,
    } profile_step_transition_t;

    typedef struct
    {
        profile_step_exit_type_t type;
        profile_step_exit_condition_t condition;
        double value;
    } profile_step_exit_t;

    typedef struct
    {
        char *name;
        double temperature;
        profile_step_sensor_t sensor;
        profile_step_pump_t pump;
        profile_step_transition_t transition;
        double pressure;
        double flow;
        double seconds;
        double volume;
        double weight;
        profile_step_limiter_t *limiter;
        profile_step_exit_t *exit;
    } profile_step_t;

    typedef struct
    {
        char *title;
        char *author;
        char *notes;
        char *beverage_type;
        double tank_temperature;
        double target_weight;
        double target_volume;
        double target_volume_count_start;
        char *legacy_profile_type;
        char *type;
        char *lang;
        bool hidden;
        char *reference_file;
        char *changes_since_last_espresso;
        char *version;
        int step_count;
        profile_step_t **steps;
    } profile_content_t;

    cJSON *pc_json_from_str(char *);
    profile_content_t *pc_from_json(cJSON *json_obj);
    void pc_dump(profile_content_t *pc);
    void pc_delete(profile_content_t **pc);
    cJSON *pc_from_pc(profile_content_t *pc);
    double pc_get_brew_temp(profile_content_t *pc);
    void pc_adjust_brew_temp(profile_content_t *pc, double target_temp);

#ifdef __cplusplus
}
#endif
