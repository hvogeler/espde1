#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "display/wavesharelcd7/display_init.h"
#include "ui/view01.h"
#include "sdcard/sd_card.h"

static char *TAG = "de1";

void handle_filename(char *fn) {
    ESP_LOGI(TAG, "File: %s", fn);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Hello Decent");
    display_init();
    touch_init();
    ESP_ERROR_CHECK(lvgl_init());

    // Setup backlight
    // ESP_ERROR_CHECK(lcd_bl_on());

    // Create UI
    make_widget_tree();

    ESP_LOGI(TAG, "Call sd_card_init()");
    if (sd_card_init() == ESP_OK)
    {
        ESP_LOGI(TAG, "sd_card_init() successful");
    } else {
        ESP_LOGI(TAG, "sd_card_init() failed");
    }
    // sd_card_test();

    esp_err_t ret = list_directory("/sdcard/profiles", ".json", handle_filename);
    close_sdcard();
    
    vTaskDelay(pdMS_TO_TICKS(1000));

    lcd_bl_off();
    vTaskDelay(pdMS_TO_TICKS(1000));

    lcd_bl_on();
    vTaskDelay(pdMS_TO_TICKS(1000));

    lcd_bl_off();
    vTaskDelay(pdMS_TO_TICKS(1000));

    lcd_bl_on();
    vTaskDelay(pdMS_TO_TICKS(1000));

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    }
}