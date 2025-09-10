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
#include "ui/brew_screen/main_pane.h"
#include "sdcard/util.h"
#include "sdcard/worker.h"
#include "de1/profile/profile.h"
#include "esp_heap_trace.h"
#include "de1/machine/de1_machine.h"
#include "de1/ble.h"
#include "de1/machine/de1_state.h"
#include "de1/shot/de1_numbers.h"
#include "ui/components/header.h"
#include "esp_lvgl_port.h"
#include "global_constants.h"
#include "de1/machine/shot_info_simulator.h"

// TODO: Only update UI on state change on de1_machine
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

    de1_machine_init();

    navi_init();
    ESP_ERROR_CHECK(uia_init());

#if ENABLE_BLE_CONNECT
    ESP_LOGI(TAG, "BLE Connection enabled");
    if (de1_machine_lock(1000, "main-2"))
    {
        if (!de1_get_is_ble_connected())
        {
            ble_de1_connect();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
        // de1_set_machine_params();

        de1_machine_unlock();
    }
#else
    ESP_LOGW(TAG, "BLE Connection disabled");
#endif

    ESP_ERROR_CHECK(profiles_init());
    if (profiles_lock(1000))
    {
        ESP_ERROR_CHECK(profiles_load());
        profiles_unlock();
    }
    // ESP_ERROR_CHECK(close_sdcard());
    navi_brew_screen();

    lcd_bl_on();

#if SIMULATE_SHOT_INFO
    sim_init();
    sim_simulator_task(NULL);
#endif

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        // heap_trace_dump();
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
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
