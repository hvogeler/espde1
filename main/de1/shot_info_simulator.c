#include "shot_info_simulator.h"
#include "shot_types/de1_shot_desc.h"
#include "shot_types/de1_shot_info.h"
#include "ui/brew_screen/state_pane.h"
#include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_lvgl_port.h"
#include "../ui/components/shot_chart.h"

static char *TAG = "shot_info_simulator";
static SemaphoreHandle_t sim_sem = NULL;
static sim_state_t sim_state = SIM_STOPPED;
// QueueHandle_t sim_cmdq = NULL;

#define MAXFRAMES 10
de1_shot_desc_t shot_desc = {
    .header_v = 0,
    .no_frames = 0,
    .max_flow = 0,
    .min_pressure = 0,
    .no_preinfuse_frames = 0,
};

static de1_shot_frame_t shot_frames[MAXFRAMES + 1];

void sim_init()
{
    if (!sim_sem)
    {
        sim_sem = xSemaphoreCreateBinary();
        xSemaphoreGive(sim_sem);
    }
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
    shot_desc.header_v = 0;
    shot_desc.no_frames = 0;
    shot_desc.no_preinfuse_frames = 0;

    // if (sim_cmdq == NULL)
    // {
    //     sim_cmdq = xQueueCreate(10, sizeof(sim_cmd_t));
    //     if (sim_cmdq == NULL)
    //     {
    //         ESP_LOGE(TAG, "Failed to create sd command queue");
    //         return ESP_FAIL;
    //     }
    // }
}

esp_err_t sim_run()
{
    if (sim_lock(1000))
    {
        if (shot_desc.header_v == 0 || shot_desc.no_frames == 0)
        {
            ESP_LOGW(TAG, "Shot Simulator not initialized");
            xSemaphoreGive(sim_sem);
            return ESP_FAIL;
        }
        ESP_LOGI(TAG, "Start Shot Info simulation");
        sim_state = SIM_RUNNING;
        xSemaphoreGive(sim_sem);
    }

    return ESP_OK;
}

void sim_stop()
{
    if (sim_lock(1000))
    {
        sim_state = SIM_STOPPED;
        xSemaphoreGive(sim_sem);
    }
}

void sim_set_shot_desc(uint8_t number_of_frames)
{
    if (sim_lock(1000))
    {
        shot_desc.header_v = 1;
        shot_desc.no_frames = number_of_frames;
        shot_desc.no_preinfuse_frames = 1;
        xSemaphoreGive(sim_sem);
    }
}

void sim_add_frame(de1_shot_frame_t *frame, int frame_no)
{
    if (frame_no > MAXFRAMES)
    {
        ESP_LOGE(TAG, "frame_no too large. Not adding frame to simulation");
        return;
    }
    if (sim_lock(1000))
    {
        memcpy(&shot_frames[frame_no], frame, sizeof(de1_shot_frame_t));
        xSemaphoreGive(sim_sem);
    }
}

static void make_shot_info_from_frame(de1_shot_frame_t *frame, de1_shot_info_t *shot_info)
{
    si_set_frame_number(shot_info, frame->frame_to_write);
    si_set_group_flow(shot_info, 0);
    si_set_group_pressure(shot_info, 0);
    if (frame->frame_flag & FLAG_CTRLF)
    {
        si_set_group_flow(shot_info, sf_get_set_val(frame) - .3);
    }
    else
    {
        si_set_group_pressure(shot_info, sf_get_set_val(frame) - .3);
    }
    si_set_head_temp(shot_info, sf_get_temp(frame));
    si_set_mix_temp(shot_info, sf_get_temp(frame) + 1);

    si_set_set_group_flow(shot_info, 0);

    si_set_set_group_pressure(shot_info, 9);
    si_set_set_head_temp(shot_info, 92);
    si_set_set_mix_temp(shot_info, 93);
    si_set_steam_temp(shot_info, 155);
    si_set_timer(shot_info, 0);
}

// TODO: do simulation by going through the frames and emitting shot_info values every second
void sim_simulator_task(void *param)
{
    uint32_t seconds = 0;
    sim_state_t state = SIM_STOPPED;

    while (1)
    {
        if (sim_lock(1000))
        {
            state = sim_state;
            xSemaphoreGive(sim_sem);
        }

        if (state == SIM_RUNNING)
        {
            if (sim_lock(1000))
            {
                if (shot_desc.header_v != 1 || shot_desc.no_frames == 0)
                {
                    ESP_LOGE(TAG, "Simulator not initialized, not run");
                    xSemaphoreGive(sim_sem);
                    goto finally;
                }
                cleanup_realtime_chart();
                ESP_LOGI(TAG, "---------- Simulation Started ----------");
                for (int frame_no = 0; frame_no < shot_desc.no_frames; frame_no++)
                {
                    de1_shot_info_t shot_info;
                    make_shot_info_from_frame(&shot_frames[frame_no], &shot_info);

                    if (lvgl_port_lock(1000))
                    {
                        sp_set_state_value("READY");
                        sp_set_mix_value(si_get_mix_temp(&shot_info));
                        sp_set_group_value(si_get_head_temp(&shot_info));
                        sp_set_flow_value(si_get_group_flow(&shot_info));
                        sp_set_pressure_value(si_get_group_pressure(&shot_info));
                        sp_set_weight_value(22.0);

                        data_record_t d = {
                            .value1 = si_get_group_pressure(&shot_info),
                            .value2 = si_get_group_flow(&shot_info),
                            .value3 = si_get_head_temp(&shot_info),
                        };
                        update_chart_data(d);

                        lvgl_port_unlock();
                    }

                    for (int j = 0; j < 3; j++)
                    {
                        si_set_timer(&shot_info, seconds);

                        char *log = de1_shot_info_print(&shot_info);
                        ESP_LOGI(TAG, "Simulating Shot Info for Frame %2d: \n%s", frame_no, log);

                        // TODO: here somehow cause this data to be added as chart points to the UI chart
                        // In particular: group_pressure, group_flow and group_temp.

                        if (lvgl_port_lock(1000))
                        {
                            data_record_t d = {
                                .value1 = si_get_group_pressure(&shot_info),
                                .value2 = si_get_group_flow(&shot_info),
                                .value3 = si_get_head_temp(&shot_info),
                            };
                            update_chart_data(d);

                            lvgl_port_unlock();
                        }

                        seconds++;
                        vTaskDelay(pdMS_TO_TICKS(1000));
                    }
                }
            finally:
                sim_state = SIM_STOPPED;
                seconds = 0;
                ESP_LOGI(TAG, "---------- Simulation Ended ----------");
                xSemaphoreGive(sim_sem);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

bool sim_lock(int timeout_ms)
{
    if (sim_sem == NULL)
    {
        ESP_LOGE(TAG, "Simulator not initialized. Mutex not initialized");
        return false;
    }

    if (xSemaphoreTake(sim_sem, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(TAG, "lock refused");
        return false;
    }
}