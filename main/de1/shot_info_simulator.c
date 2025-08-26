#include "shot_info_simulator.h"
#include "shot_types/de1_shot_desc.h"
#include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include "freertos/queue.h"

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
                ESP_LOGI(TAG, "---------- Simulation Started ----------");
                for (int frame_no = 0; frame_no < shot_desc.no_frames; frame_no++)
                {
                    for (int j = 0; j < 3; j++)
                    {
                        // TODO: Fake shot_info records here instead of these example prints
                        char *pump_mode = shot_frames[frame_no].frame_flag & FLAG_CTRLF ? "Flow" : "Pressure";
                        ESP_LOGI(TAG, "Second %3d: Simulating Shot Info for Frame %2d: %s: %.1f", seconds, frame_no, pump_mode, (double)shot_frames[frame_no].set_val / 16);
                        seconds++;
                        vTaskDelay(pdMS_TO_TICKS(1000));
                    }
                }
            finally:
                sim_state = SIM_STOPPED;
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