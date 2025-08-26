#pragma once
#include "shot_types/de1_shot_frame.h"
#include "esp_log.h"
#include "esp_err.h"

typedef enum sim_state
{
    SIM_RUNNING,
    SIM_STOPPED,
} sim_state_t;

void sim_simulator_task(void *param);
void sim_add_frame(de1_shot_frame_t *frame, int frame_no);
void sim_set_shot_desc(uint8_t number_of_frames);
void sim_stop();
esp_err_t sim_run();
void sim_init();
bool sim_lock(int timeout_ms);