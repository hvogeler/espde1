#include "de1_shot_frame.h"
#include "../ble.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "de1_numbers.h"

static char *TAG = "de1_shot_frame";

extern struct gattc_profile_inst gl_profile_tab[];

uint8_t makeFlag(profile_step_t *step)
{
    uint8_t flag = 0;
    if (strcmp(step->pump, "pressure") == 0)
    {
        flag = flag | (1 << 0);
    }

    // exit early
    flag = flag | (1 << 1);

    // Greater ==1 or Less ==0?
    // if (step->limiter != NULL) {

    // }
    return flag;
}

// TODO: Continue here with shot frame
void de1_shot_frame_new(de1_shot_frame_t *frame, uint8_t frame_number, profile_step_t *step)
{
    frame->frame_to_write = frame_number;
    uint8_t duration = 0;
    esp_err_t ret = encode817(step->seconds, &duration);
    if (ret == ESP_OK)
    {
        frame->frame_len = duration;
        ESP_LOGI(TAG, "Flag = %02X", makeFlag(step));
    }
    else
    {
        frame->frame_len = 0;
    }
}

void de1_send_shot_frame(de1_shot_frame_t *frame)
{
    char *frame_log = de1_shot_frame_print(frame);
    ESP_LOGI(TAG, "Sending shot frame %s to DE1", frame_log);
    heap_caps_free(frame_log);
    de1_ble_write_char((uint8_t *)&frame, sizeof(de1_shot_frame_t), gl_profile_tab[PROFILE_A_APP_ID].shot_frame_char_handle);
}

char *de1_shot_frame_print(de1_shot_frame_t *frame)
{
    char *buf = heap_caps_calloc(250, sizeof(char), MALLOC_CAP_SPIRAM);
    snprintf(buf, 250, "{ frame: %d, duration: %.1f }",
             frame->frame_to_write,
             decode817(frame->frame_len));
    return buf;
}
