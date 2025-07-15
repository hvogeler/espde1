#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "display/wavesharelcd7/display_init.h"
#include "ui/navi.h"
#include "sdcard/util.h"
#include "sdcard/worker.h"
#include "de1/profile.h"

static char *TAG = "de1";

void app_main(void)
{
    ESP_LOGI(TAG, "Hello Decent");
    display_init();
    touch_init();
    ESP_ERROR_CHECK(lvgl_init());

    ESP_LOGI(TAG, "Call sd_card_init()");
    ESP_ERROR_CHECK(sd_card_init());
    ESP_ERROR_CHECK(sd_worker_init());

    navi_init();

    ESP_ERROR_CHECK(profiles_init());
    ESP_ERROR_CHECK(profiles_load());
    // ESP_ERROR_CHECK(close_sdcard());

    lcd_bl_on();

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    }
}