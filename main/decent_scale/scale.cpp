#include "scale.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

extern "C"
{
#include "ble.h"
#include "decent_scale_ble.h"
}
#include "ui/ui_actor.h"

static ds_scale_t ds_scale = {
    .weight = 0,
    .is_ble_connected = false,
};

static uint8_t tare[] = {0x03, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x0c};
static uint8_t led_on_gram[] = {0x03, 0x0a, 0x01, 0x01, 0x00, 0x00, 0x09};
static uint8_t led_on_ounce[] = {0x03, 0x0a, 0x01, 0x01, 0x01, 0x00, 0x08};
static uint8_t led_off[] = {0x03, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x09};

static uint8_t power_off[] = {0x03, 0x0a, 0x02, 0x00, 0x00, 0x00, 0x0b};

static uint8_t timer_on[] = {0x03, 0x0b, 0x03, 0x00, 0x00, 0x00, 0x0b};
static uint8_t timer_off[] = {0x03, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x08};
static uint8_t timer_reset[] = {0x03, 0x0b, 0x02, 0x00, 0x00, 0x00, 0x0a};

static char *TAG = "ds_scale";
static SemaphoreHandle_t ds_scale_mutex = NULL;

void scale_set_is_ble_connected(bool v)
{
    ds_scale.is_ble_connected = v;
}

bool scale_get_is_ble_connected()
{
    return ds_scale.is_ble_connected;
}

bool scale_lock(int timeout_ms, char *loc)
{
    if (ds_scale_mutex == NULL)
    {
        ds_scale_mutex = xSemaphoreCreateMutex();
    }
    if (xSemaphoreTake(ds_scale_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
    {
        return true;
    }
    else
    {
        ESP_LOGW(TAG, "lock refused at source_id: %s", loc);
        return false;
    }
}

void scale_unlock()
{
    if (!ds_scale_mutex)
    {
        ESP_LOGE(TAG, "Unlocking of uninitialized mutex failed. Call ds_scale_lock() first");
        return;
    }
    xSemaphoreGive(ds_scale_mutex);
}

void scale_set_weight(double v)
{
    if ((v - ds_scale.weight) < 0.1 && (v - ds_scale.weight) > -0.1)
    {
        return;
    }

    ESP_LOGI(TAG, "Weight updated: %.1f g", v);
    ds_scale.weight = v;
    uia_cmd_t cmd;
    uia_cmd_init(&cmd, UIA_WRITE, UIA_SCALE_WEIGHT, &ds_scale.weight, "scale-1");
    uia_send(&cmd);
}

double scale_get_weight()
{
    return ds_scale.weight;
}

void scale_tare()
{
    ESP_LOGI(TAG, "Sending TARE to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(tare, sizeof(tare), tmp_charac->handle);
}

void scale_led_on_gram()
{
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ESP_LOGI(TAG, "Sending LED_ON_GRAM to scale, charac handle %d", tmp_charac->handle);
    ble_ds_write_char(led_on_gram, sizeof(tare), tmp_charac->handle);
}

void scale_led_on_ounce()
{
    ESP_LOGI(TAG, "Sending LED_ON_OUNCE to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(led_on_ounce, sizeof(tare), tmp_charac->handle);
}

void scale_led_off()
{
    ESP_LOGI(TAG, "Sending LED_OFF to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(led_off, sizeof(tare), tmp_charac->handle);
}

void scale_power_off()
{
    ESP_LOGI(TAG, "Sending POWER_OFF to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(power_off, sizeof(tare), tmp_charac->handle);
}

void scale_timer_on()
{
    ESP_LOGI(TAG, "Sending TIMER ON to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(timer_on, sizeof(tare), tmp_charac->handle);
}

void scale_timer_off()
{
    ESP_LOGI(TAG, "Sending TIMER OFF to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(timer_off, sizeof(tare), tmp_charac->handle);
}

void scale_timer_reset()
{
    ESP_LOGI(TAG, "Sending TIMER RESET to scale");
    de1_charac_t *tmp_charac = ble_find_charac_by_uuid(ds_characs, DECENT_SCALE_CHARAC_NUM, DECENT_SCALE_CHARAC_SET);
    ble_ds_write_char(timer_reset, sizeof(tare), tmp_charac->handle);
}

void set_unit(enum unit_t unit)
{
    if (unit == GRAM)
    {
        scale_led_on_gram();
    }
    else
    {
        scale_led_on_ounce();
    }
}