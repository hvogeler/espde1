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

static char *TAG = "de1";

#define NUM_RECORDS 100
static heap_trace_record_t trace_record[NUM_RECORDS];

void app_main(void)
{
    ESP_ERROR_CHECK(heap_trace_init_standalone(trace_record, NUM_RECORDS));
    // ESP_ERROR_CHECK(heap_trace_start(HEAP_TRACE_LEAKS));

    display_init();
    touch_init();
    ESP_ERROR_CHECK(lvgl_init());

    ESP_LOGI(TAG, "Call sd_card_init()");
    ESP_ERROR_CHECK(sd_worker_init());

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

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        // heap_trace_dump();
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    }
}