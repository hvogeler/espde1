#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "display/wavesharelcd7/display_init.h"
#include "ui/ui_actor.h"
#include "ui/navi.h"
#include "ui/brew_screen/state_pane.h"
#include "ui/brew_screen/profile_pane.h"
#include "sdcard/util.h"
#include "sdcard/worker.h"
#include "de1/profile.h"
#include "esp_heap_trace.h"
#include "de1/de1_machine.h"
#include "de1/ble.h"
#include "de1/de1_state.h"
#include "de1/shot_types/de1_numbers.h"
#include "ui/components/header.h"
#include "esp_lvgl_port.h"
#include "global_constants.h"
#include "de1/shot_info_simulator.h"

// TODO: Timer should only show seconds since start ESPRESSO, start STEAM, start FLUSH, start WATER
// TODO: centralize UI updates into an actor task using queues
// TODO: Remove data model from widgets (e.g. chart widget) into a controller that drives the widget
// TODO: Turn on the machine (into idle/ready state) when starting the program
// TODO: "Not Connected" in header does not turn off if the machine is turned on later
// TODO: Only allow actions (send profile) when machine is in idle/ready state
// TODO: send profile to machine
// TODO: send steam flow to machine (memory set)
// TODO: send flush duration to machine
// TODO: add scale ble code to read weight and stop at weight
static char *TAG = "de1";

#define NUM_RECORDS 100

static heap_trace_record_t trace_record[NUM_RECORDS];

static esp_err_t tests();

static void monitor_de1_state_task(void *pv_params)
{
    ESP_LOGI(TAG, "Starting BLE monitoring task");
    bool is_ble_connected = false;
    while (1)
    {
        if (de1_machine_lock(1000, "main-1"))
        {
            bool is_ble_toggled = false;
            if (de1_is_connected() && !is_ble_connected)
            {
                is_ble_connected = true;
                is_ble_toggled = true;
            }
            if (!de1_is_connected() && is_ble_connected)
            {
                is_ble_connected = false;
                is_ble_toggled = true;
            }

            de1_machine_t *de1_machine = de1_get_machine();

            if (lvgl_port_lock(10000))
            {
                if (is_ble_toggled)
                {
                    uia_cmd_t cmd;
                    uia_cmd_init(&cmd);
                    cmd.caller = "main-1";
                    cmd.data = &is_ble_connected;
                    uia_send(&cmd);

                    // header_set_connected(is_ble_connected);
                }
                if (de1_machine->state == DE1_STATE_IDLE)
                {
                    pp_set_state_value(de1_substate_to_string(de1_machine->substate));
                }
                else
                {
                    pp_set_state_value(de1_state_to_string(de1_machine->state));
                }
                lvgl_port_unlock();
            }
            de1_machine_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(heap_trace_init_standalone(trace_record, NUM_RECORDS));
    // ESP_ERROR_CHECK(heap_trace_start(HEAP_TRACE_LEAKS));

    ESP_ERROR_CHECK(tests());

    display_init();
    touch_init();
    ESP_ERROR_CHECK(lvgl_init());

    ESP_LOGI(TAG, "Call sd_card_init()");
    ESP_ERROR_CHECK(sd_worker_init());

    ESP_ERROR_CHECK(uia_init());

#if ENABLE_BLE_CONNECT
    ESP_LOGI(TAG, "BLE Connection enabled");
    if (de1_machine_lock(1000, "main-2"))
    {
        if (!de1_is_connected())
        {
            de1_connect();
        }
        de1_machine_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
#else
    ESP_LOGW(TAG, "BLE Connection disabled");
#endif

    navi_init();
    ESP_ERROR_CHECK(profiles_init());
    if (profiles_lock(1000))
    {
        ESP_ERROR_CHECK(profiles_load());
        profiles_unlock();
    }
    // ESP_ERROR_CHECK(close_sdcard());
    navi_next_screen();

    lcd_bl_on();

#if SIMULATE_SHOT_INFO
    sim_init();
    sim_simulator_task(NULL);
#endif

#if ENABLE_BLE_CONNECT
    BaseType_t task_created = xTaskCreate(
        monitor_de1_state_task,   // Task function
        "monitor_de1_state_task", // Task name
        4096,                     // Stack size
        NULL,                     // Parameters
        5,                        // Priority
        NULL                      // Task handle
    );
#endif

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        // heap_trace_dump();
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
        uia_cmd_t cmd;
        uia_cmd_init(&cmd);
        cmd.caller = "main";
        uia_send(&cmd);
        // stack size dump
        BaseType_t remaining_stack = uxTaskGetStackHighWaterMark(NULL);
        ESP_LOGI(TAG, "Free stack: %lu bytes", remaining_stack * sizeof(StackType_t));
    }
}

static esp_err_t tests()
{
    double r = decode817(42);
    ESP_LOGI(TAG, "decode817(42) = 4.2 = %.1f", r);
    if (r != 4.2)
    {
        return ESP_FAIL;
    }

    r = decode817(97);
    ESP_LOGI(TAG, "decode817(97) = 9.7 = %.1f", r);
    if (r != 9.7)
    {
        return ESP_FAIL;
    }

    r = decode817(0x8f);
    ESP_LOGI(TAG, "decode817(0x8f) = 15 = %.1f", r);
    if (r != 15.0)
    {
        return ESP_FAIL;
    }

    uint8_t ri = 0;
    ESP_ERROR_CHECK(encode817(9.7, &ri));
    ESP_LOGI(TAG, "encode817(9.7) = 97 = %d", ri);
    if (ri != 97)
    {
        return ESP_FAIL;
    }

    ESP_ERROR_CHECK(encode817(14.9, &ri));
    ESP_LOGI(TAG, "encode817(14.9) = 0x8f = 0x%02x", ri);
    if (ri != 0x8f)
    {
        return ESP_FAIL;
    }

    return ESP_OK;
}
