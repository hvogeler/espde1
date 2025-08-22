#pragma once
#include <string.h>
#include <stdbool.h>
#include "cJSON.h"

typedef struct
{
    double value;
    double range;
} profile_step_limiter_t;

typedef enum pump_measure_enum
{
    flow,
    pressure,
} profile_step_pump_measure_t;

typedef enum step_exit_condition_enum
{
    over,
    under,
} profile_step_exit_condition_t;

typedef struct
{
    profile_step_pump_measure_t type;
    profile_step_exit_condition_t condition;
    double value;
} profile_step_exit_t;

typedef struct
{
    char *name;
    double temperature;
    char *sensor;
    char *pump;
    char *transition;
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
