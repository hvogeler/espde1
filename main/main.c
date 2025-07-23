#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "display/wavesharelcd7/display_init.h"
#include "ui/navi.h"
#include "sdcard/util.h"
#include "sdcard/worker.h"
#include "de1/profile.h"
#include "esp_heap_trace.h"
#include "de1/de1_machine.h"
#include "de1/ble.h"
#include "de1/de1_state.h"
#include "ui/components/header.h"
#include "esp_lvgl_port.h"

static char *TAG = "de1";

#define NUM_RECORDS 100
static heap_trace_record_t trace_record[NUM_RECORDS];

static void monitor_ble_connect_state_task(void *pv_params)
{
    ESP_LOGI(TAG, "Starting BLE monitoring task");
    bool is_currently_connected = false;
    while (1)
    {
        if (de1_lock(1000))
        {
            bool is_toggled = false;
            if (de1_is_connected() && !is_currently_connected)
            {
                is_currently_connected = true;
                is_toggled = true;
            }
            if (!de1_is_connected() && is_currently_connected)
            {
                is_currently_connected = false;
                is_toggled = true;
            }
            if (is_toggled)
            {
                if (lvgl_port_lock(10000))
                {
                    header_set_connected(is_currently_connected);
                    lvgl_port_unlock();
                }
            }
            de1_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(heap_trace_init_standalone(trace_record, NUM_RECORDS));
    // ESP_ERROR_CHECK(heap_trace_start(HEAP_TRACE_LEAKS));

    display_init();
    touch_init();
    ESP_ERROR_CHECK(lvgl_init());

    ESP_LOGI(TAG, "Call sd_card_init()");
    ESP_ERROR_CHECK(sd_worker_init());

    if (de1_lock(1000))
    {
        if (!de1_is_connected())
        {
            de1_connect();
        }
        de1_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(3000));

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

    BaseType_t task_created = xTaskCreate(
        monitor_ble_connect_state_task,   // Task function
        "monitor_ble_connect_state_task", // Task name
        4096,                             // Stack size
        NULL,                             // Parameters
        5,                                // Priority
        NULL                              // Task handle
    );

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        // heap_trace_dump();
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    }
}