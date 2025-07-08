#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "display/wavesharelcd7/display_init.h"
#include "ui/view01.h"

static char *TAG = "de1";

void app_main(void)
{
    ESP_LOGI(TAG, "Hello Decent");
    display_init();
    // touch_init();
    ESP_ERROR_CHECK(lvgl_init());

    // Setup backlight
    ESP_ERROR_CHECK(lcd_bl_on());

    // Create UI
    make_widget_tree();

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    }
}