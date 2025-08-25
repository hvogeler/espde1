#include "shot_info_simulator.h"
#include "shot_types/de1_shot_frame.h"
#include "shot_types/de1_shot_desc.h"
#include "esp_log.h"

static char *TAG = "shot_info_simulator";

#define MAXFRAMES 10
de1_shot_desc_t shot_desc = {
    .shot_desc_header_v = 0,
    .shot_desc_no_frames = 0,
    .shot_desc_max_flow = 0,
    .shot_desc_min_pressure = 0,
    .shot_desc_no_preinfuse_frames = 0,
};

de1_shot_frame_t shot_frames[MAXFRAMES + 1];

void init()
{
    for (int i = 0; i < MAXFRAMES; i++)
    {
        shot_frames[i].frame_flag = 0;
        shot_frames[i].frame_len = 0;
        shot_frames[i].frame_to_write = 0;
        shot_frames[i].max_vol = 0;
        shot_frames[i].set_val = 0;
        shot_frames[i].temp = 0;
        shot_frames[i].trigger_val = 0;
    }
}

void add_frame(de1_shot_frame_t *frame, int frame_no)
{
    if (frame_no > MAXFRAMES)
    {
        ESP_LOGE(TAG, "frame_no too large. Not adding frame to simulation");
        return;
    }
    memcpy(&shot_frames[frame_no], frame, sizeof(de1_shot_frame_t));
}

// TODO: do simulation by going through the frames and emitting shot_info values every second
