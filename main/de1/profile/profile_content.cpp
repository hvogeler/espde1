#include "profile_content.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

static char *TAG = "profile_content";

static void pc_free_obj(void *ptr);
static char *get_json_str(cJSON *json_obj, char *attr_name);
static double get_json_double(cJSON *json_obj, char *attr_name);
static bool get_json_bool(cJSON *json_obj, char *attr_name);

void pc_dump(profile_content_t *pc)
{
    ESP_LOGI(TAG, "\ntitle: %s\nnotes: %s\ntarget_weight: %f\nhidden: %d",
             pc->title, pc->notes, pc->target_weight, pc->hidden);
    for (int i = 0; i < pc->step_count; i++)
    {
        ESP_LOGI(TAG, "   - Step: %s", pc->steps[i]->name);
    }
}

cJSON *pc_from_pc(profile_content_t *pc)
{
    cJSON *pc_json = cJSON_CreateObject();
    cJSON_AddStringToObject(pc_json, "title", pc->title);
    cJSON_AddStringToObject(pc_json, "author", pc->author);
    cJSON_AddStringToObject(pc_json, "notes", pc->notes);
    cJSON_AddStringToObject(pc_json, "beverage_type", pc->beverage_type);
    cJSON_AddNumberToObject(pc_json, "tank_temperature", pc->tank_temperature);
    cJSON_AddNumberToObject(pc_json, "target_weight", pc->target_weight);
    cJSON_AddNumberToObject(pc_json, "target_volume", pc->target_volume);
    cJSON_AddNumberToObject(pc_json, "target_volume_count_start", pc->target_volume_count_start);
    cJSON_AddStringToObject(pc_json, "legacy_profile_type", pc->legacy_profile_type);
    cJSON_AddStringToObject(pc_json, "type", pc->type);
    cJSON_AddStringToObject(pc_json, "lang", pc->lang);
    cJSON_AddBoolToObject(pc_json, "hidden", pc->hidden);
    cJSON_AddStringToObject(pc_json, "reference_file", pc->reference_file);
    cJSON_AddStringToObject(pc_json, "changes_since_last_espresso", pc->changes_since_last_espresso);
    cJSON_AddStringToObject(pc_json, "version", pc->version);

    cJSON *steps_json = NULL;
    steps_json = cJSON_AddArrayToObject(pc_json, "steps");

    for (int i = 0; i < pc->step_count; i++)
    {
        cJSON *step_json = cJSON_CreateObject();
        cJSON_AddStringToObject(step_json, "name", pc->steps[i]->name);
        cJSON_AddNumberToObject(step_json, "temperature", pc->steps[i]->temperature);

        if (pc->steps[i]->sensor == sensor_coffee)
        {
            cJSON_AddStringToObject(step_json, "sensor", "coffee");
        }
        else
        {
            cJSON_AddStringToObject(step_json, "sensor", "water");
        }

        if (pc->steps[i]->pump == pump_pressure)
        {
            cJSON_AddStringToObject(step_json, "pump", "pressure");
        }
        else
        {
            cJSON_AddStringToObject(step_json, "pump", "flow");
        }

        if (pc->steps[i]->transition == transition_fast)
        {
            cJSON_AddStringToObject(step_json, "transition", "fast");
        }
        else
        {
            cJSON_AddStringToObject(step_json, "transition", "smooth");
        }

        cJSON_AddNumberToObject(step_json, "pressure", pc->steps[i]->pressure);
        cJSON_AddNumberToObject(step_json, "flow", pc->steps[i]->flow);
        cJSON_AddNumberToObject(step_json, "seconds", pc->steps[i]->seconds);
        cJSON_AddNumberToObject(step_json, "volume", pc->steps[i]->volume);
        cJSON_AddNumberToObject(step_json, "weight", pc->steps[i]->weight);

        if (pc->steps[i]->limiter != NULL)
        {
            cJSON *limiter_json = cJSON_CreateObject();
            cJSON_AddNumberToObject(limiter_json, "value", pc->steps[i]->limiter->value);
            cJSON_AddNumberToObject(limiter_json, "range", pc->steps[i]->limiter->range);
            cJSON_AddItemToObject(step_json, "limiter", limiter_json);
        }

        if (pc->steps[i]->exit != NULL)
        {
            cJSON *exit_json = cJSON_CreateObject();
            cJSON_AddNumberToObject(exit_json, "value", pc->steps[i]->exit->value);
            cJSON_AddStringToObject(exit_json, "type", pc->steps[i]->exit->type == exit_type_pressure ? "pressure" : "flow");
            cJSON_AddStringToObject(exit_json, "condition", pc->steps[i]->exit->condition == exit_cond_under ? "under" : "over");
            cJSON_AddItemToObject(step_json, "exit", exit_json);
        }
        cJSON_AddItemToArray(steps_json, step_json);
    }

    return pc_json;
}

// Consumes *json_obj
// Returns a pointer that must be freed by caller
profile_content_t *pc_from_json(cJSON *json_obj)
{
    profile_content_t *pc = static_cast<profile_content_t *>(heap_caps_malloc(sizeof(profile_content_t), MALLOC_CAP_SPIRAM));

    pc->title = get_json_str(json_obj, "title");
    pc->author = get_json_str(json_obj, "author");
    pc->notes = get_json_str(json_obj, "notes");
    pc->beverage_type = get_json_str(json_obj, "beverage_type");
    pc->type = get_json_str(json_obj, "type");
    pc->lang = get_json_str(json_obj, "lang");
    pc->reference_file = get_json_str(json_obj, "reference_file");
    pc->changes_since_last_espresso = get_json_str(json_obj, "changes_since_last_espresso");
    pc->version = get_json_str(json_obj, "version");
    pc->legacy_profile_type = get_json_str(json_obj, "legacy_profile_type");

    pc->tank_temperature = get_json_double(json_obj, "tank_temperature");
    pc->target_weight = get_json_double(json_obj, "target_weight");
    pc->target_volume_count_start = get_json_double(json_obj, "target_volume_count_start");

    pc->hidden = get_json_bool(json_obj, "hidden");

    cJSON *steps = cJSON_GetObjectItemCaseSensitive(json_obj, "steps");
    if (cJSON_IsArray(steps))
    {
        int step_count = cJSON_GetArraySize(steps);
        pc->steps = static_cast<profile_step_t **>(heap_caps_malloc(sizeof(profile_step_t) * step_count, MALLOC_CAP_SPIRAM));
        ESP_LOGI(TAG, "steps: %d", step_count);
        pc->step_count = step_count;
        for (int i = 0; i < step_count; i++)
        {
            // temporary CJSON objects are references into cJSON *json_obj and will be deleted
            // when json_obj gets deleted
            cJSON *step = cJSON_GetArrayItem(steps, i);

            profile_step_t *ps = static_cast<profile_step_t *>(heap_caps_malloc(sizeof(profile_step_t), MALLOC_CAP_SPIRAM));
            // profile_step_t *ps = malloc(sizeof(profile_step_t));
            ps->limiter = NULL;
            ps->exit = NULL;

            ps->name = get_json_str(step, "name");
            ps->temperature = get_json_double(step, "temperature");

            char *sensor = get_json_str(step, "sensor");
            if (sensor && strcmp(sensor, "coffee") == 0)
            {
                ps->sensor = sensor_coffee;
            }
            else
            {
                ps->sensor = sensor_water;
            }
            heap_caps_free(sensor);

            char *pump = get_json_str(step, "pump");
            if (pump && strcmp(pump, "pressure") == 0)
            {
                ps->pump = pump_pressure;
            }
            else
            {
                ps->pump = pump_flow;
            }
            heap_caps_free(pump);

            char *transition = get_json_str(step, "transition");
            if (transition && strcmp(transition, "fast") == 0)
            {
                ps->transition = transition_fast;
            }
            else
            {
                ps->transition = transition_smooth;
            }
            heap_caps_free(transition);

            ps->pressure = get_json_double(step, "pressure");
            ps->pressure = ps->pressure < 0 ? 0 : ps->pressure;
            ps->flow = get_json_double(step, "flow");
            ps->flow = ps->flow < 0 ? 0 : ps->flow;
            ps->seconds = get_json_double(step, "seconds");
            ps->volume = get_json_double(step, "volume");
            ps->weight = get_json_double(step, "weight");

            cJSON *psl = cJSON_GetObjectItemCaseSensitive(step, "limiter");
            if (psl != NULL)
            {
                ps->limiter = static_cast<profile_step_limiter_t *>(heap_caps_malloc(sizeof(profile_step_limiter_t), MALLOC_CAP_SPIRAM));
                ps->limiter->value = get_json_double(psl, "value");
                ps->limiter->range = get_json_double(psl, "range");
            }

            cJSON *psexit = cJSON_GetObjectItemCaseSensitive(step, "exit");
            if (psexit != NULL)
            {
                ps->exit = static_cast<profile_step_exit_t *>(heap_caps_malloc(sizeof(profile_step_exit_t), MALLOC_CAP_SPIRAM));
                ps->exit->value = get_json_double(psexit, "value");

                char *pump_measure_type = get_json_str(psexit, "type");
                ps->exit->type = exit_type_flow;
                if (pump_measure_type && strcasecmp(pump_measure_type, "pressure") == 0)
                {
                    ps->exit->type = exit_type_pressure;
                }

                char *exit_condition = get_json_str(psexit, "condition");
                ps->exit->condition = exit_cond_under;
                if (exit_condition && strcasecmp(exit_condition, "over") == 0)
                {
                    ps->exit->condition = exit_cond_over;
                }
            }
            pc->steps[i] = ps;
        }
    }

    cJSON_Delete(json_obj);
    return pc;
}

cJSON *pc_json_from_str(char *s)
{
    cJSON *json_obj = cJSON_Parse(s);
    if (json_obj == NULL)
    {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL)
        {
            ESP_LOGE(TAG, "Error parsing json: %s\n", error_ptr);
        }
        return NULL;
    }
    return json_obj;
}

// free all memory held by *pc_ptr AND
// set *pc_ptr to NULL
void pc_delete(profile_content_t **pc_ptr)
{
    profile_content_t *pc = *pc_ptr;
    if (pc)
    {
        pc_free_obj(pc->title);
        pc_free_obj(pc->author);
        pc_free_obj(pc->notes);
        pc_free_obj(pc->beverage_type);
        pc_free_obj(pc->legacy_profile_type);
        pc_free_obj(pc->type);
        pc_free_obj(pc->lang);
        pc_free_obj(pc->reference_file);
        pc_free_obj(pc->changes_since_last_espresso);
        pc_free_obj(pc->version);
        for (int i = 0; i < pc->step_count; i++)
        {
            profile_step_t *step = pc->steps[i];
            pc_free_obj(step->name);
            pc_free_obj(step->limiter);
            pc_free_obj(step->exit);
            pc_free_obj(step);
        }
        pc_free_obj(pc->steps);
        pc_free_obj(pc);
        *pc_ptr = NULL;
    }
}

double pc_get_brew_temp(profile_content_t *pc)
{
    double max_temp = 0;
    for (int i = 0; i < pc->step_count; i++)
    {
        profile_step_t *step = pc->steps[i];
        max_temp = step->temperature > max_temp ? step->temperature : max_temp;
    }
    return max_temp;
}

void pc_adjust_brew_temp(profile_content_t *pc, double adjustment)
{
    for (int i = 0; i < pc->step_count; i++)
    {
        profile_step_t *step = pc->steps[i];
        step->temperature += adjustment;
    }
}

static void pc_free_obj(void *ptr)
{
    if (ptr != NULL)
    {
        heap_caps_free(ptr);
        ptr = NULL;
    }
}

static char *get_json_str(cJSON *json_obj, char *attr_name)
{
    char *v = NULL;
    cJSON *js_attr = cJSON_GetObjectItemCaseSensitive(json_obj, attr_name);
    if (cJSON_IsString(js_attr) && js_attr->valuestring != NULL)
    {
        int len = strlen(js_attr->valuestring) + 1;
        v = static_cast<char *>(heap_caps_calloc(len, sizeof(char), MALLOC_CAP_SPIRAM));
        if (!v)
        {
            ESP_LOGE(TAG, "Can allocate memory for attribute %s", attr_name);
        }
        else
        {
            strcpy(v, js_attr->valuestring);
        }
    }
    return v;
}

static double get_json_double(cJSON *json_obj, char *attr_name)
{
    cJSON *js_attr = cJSON_GetObjectItemCaseSensitive(json_obj, attr_name);
    if (cJSON_IsNumber(js_attr))
    {
        return js_attr->valuedouble;
    }
    if (cJSON_IsString(js_attr))
    {
        char *endptr;
        double value = strtod(js_attr->valuestring, &endptr);

        if (endptr != js_attr->valuestring && *endptr == '\0')
        {
            // ESP_LOGI(TAG, "Converted value: %f", value);
        }
        else
        {
            ESP_LOGE(TAG, "Failed to convert string to double: %s = %s", attr_name, js_attr->valuestring);
            goto finally;
        }
        return value;
    }
finally:
    return 0;
}

static bool get_json_bool(cJSON *json_obj, char *attr_name)
{
    cJSON *js_attr = cJSON_GetObjectItemCaseSensitive(json_obj, attr_name);
    if (cJSON_IsNumber(js_attr))
    {
        return js_attr->valueint;
    }
    if (cJSON_IsString(js_attr))
    {
        char *endptr;
        double value = strtod(js_attr->valuestring, &endptr);

        if (endptr != js_attr->valuestring && *endptr == '\0')
        {
            ESP_LOGI(TAG, "Converted value: %f", value);
        }
        else
        {
            ESP_LOGE(TAG, "Failed to convert string to bool: %s", attr_name);
            goto finally;
        }
        return value != 0 ? true : false;
    }
finally:
    return 0;
}
