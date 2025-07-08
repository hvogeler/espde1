#include "display_init.h"
#include <string.h>

#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

#include "esp_lvgl_port.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"

#include "esp_log.h"
#include "esp_check.h"
#include "esp_heap_caps.h"

#include "hardware.h"

// #define LCD_H_RES 320
// #define LCD_V_RES 240
// #define TOUCH_H_RES LCD_V_RES
// #define TOUCH_V_RES LCD_H_RES

// #define LCD_CMD_BITS 8
// #define LCD_PARAM_BITS 8
// #define GPIO_PIN_NUM_BK_LIGHT 1

// #define LCD_BL_LEDC_TIMER LEDC_TIMER_0
// #define LCD_BL_LEDC_MODE LEDC_LOW_SPEED_MODE
// #define LCD_BL_LEDC_CHANNEL LEDC_CHANNEL_0
// #define LCD_BL_LEDC_DUTY_RES LEDC_TIMER_10_BIT
// #define LCD_BL_LEDC_DUTY (1024)
// #define LCD_BL_LEDC_FREQUENCY (10000)

// // Buffer size - use 1/8 of screen for better stability
// #define LVGL_BUFFER_SIZE (LCD_H_RES * LCD_V_RES / 8)
// #define LCD_DRAW_BUFF_DOUBLE (1)
// #define LCD_DRAW_BUFF_HEIGHT (50)
// #define LCD_BL_ON_LEVEL (1)

#define LVGL_PORT_LCD_RGB_BUFFER_NUMS (2)
#define LVGL_PORT_FULL_REFRESH (0)
#define LVGL_PORT_DIRECT_MODE (0)
#define LVGL_PORT_BUFFER_HEIGHT 20
#define LVGL_BUFFER_SIZE (LCD_H_RES * LVGL_PORT_BUFFER_HEIGHT)

static const char *TAG = "display";

// Global variables

// Hardware handles
static esp_lcd_panel_io_handle_t io_handle = NULL;
static esp_lcd_panel_handle_t panel_handle;
// static esp_lcd_touch_handle_t touch_handle;
static i2c_master_bus_handle_t i2c_bus_handle;

/* LVGL display and touch */
static lv_display_t *lvgl_disp = NULL;
static lv_indev_t *lvgl_touch_indev = NULL;

void display_init(void)
{
    ESP_LOGI(TAG, "Install RGB LCD panel driver"); // Log the start of the RGB LCD panel driver installation
    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_DEFAULT, // Set the clock source for the panel
        .timings = {
            .pclk_hz = LCD_PIXEL_CLOCK_HZ, // Pixel clock frequency
            .h_res = LCD_H_RES,            // Horizontal resolution
            .v_res = LCD_V_RES,            // Vertical resolution
            .hsync_pulse_width = 4,        // Horizontal sync pulse width
            .hsync_back_porch = 8,         // Horizontal back porch
            .hsync_front_porch = 8,        // Horizontal front porch
            .vsync_pulse_width = 4,        // Vertical sync pulse width
            .vsync_back_porch = 8,         // Vertical back porch
            .vsync_front_porch = 8,        // Vertical front porch
            .flags = {
                .pclk_active_neg = 1, // Active low pixel clock
            },
        },
        .data_width = RGB_DATA_WIDTH,                    // Data width for RGB
        .bits_per_pixel = RGB_BIT_PER_PIXEL,             // Bits per pixel
        .num_fbs = LVGL_PORT_LCD_RGB_BUFFER_NUMS,        // Number of frame buffers
        .bounce_buffer_size_px = RGB_BOUNCE_BUFFER_SIZE, // Bounce buffer size in pixels
        .sram_trans_align = 4,                           // SRAM transaction alignment
        .psram_trans_align = 64,                         // PSRAM transaction alignment
        .hsync_gpio_num = LCD_IO_RGB_HSYNC,              // GPIO number for horizontal sync
        .vsync_gpio_num = LCD_IO_RGB_VSYNC,              // GPIO number for vertical sync
        .de_gpio_num = LCD_IO_RGB_DE,                    // GPIO number for data enable
        .pclk_gpio_num = LCD_IO_RGB_PCLK,                // GPIO number for pixel clock
        .disp_gpio_num = LCD_IO_RGB_DISP,                // GPIO number for display
        .data_gpio_nums = {
            LCD_IO_RGB_DATA0,
            LCD_IO_RGB_DATA1,
            LCD_IO_RGB_DATA2,
            LCD_IO_RGB_DATA3,
            LCD_IO_RGB_DATA4,
            LCD_IO_RGB_DATA5,
            LCD_IO_RGB_DATA6,
            LCD_IO_RGB_DATA7,
            LCD_IO_RGB_DATA8,
            LCD_IO_RGB_DATA9,
            LCD_IO_RGB_DATA10,
            LCD_IO_RGB_DATA11,
            LCD_IO_RGB_DATA12,
            LCD_IO_RGB_DATA13,
            LCD_IO_RGB_DATA14,
            LCD_IO_RGB_DATA15,
        },
        .flags = {
            .fb_in_psram = 1, // Use PSRAM for framebuffer
        },
    };

    // Create a new RGB panel with the specified configuration
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &panel_handle));

    ESP_LOGI(TAG, "Initialize RGB LCD panel");         // Log the initialization of the RGB LCD panel
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle)); // Initialize the LCD panel

    // ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    // ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    // ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, false));
    // ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel_handle, true));
    // ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    // ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));

    ESP_LOGI(TAG, "Display initialized");
}

// void touch_init(void)
// {
//     esp_lcd_panel_io_handle_t tp_io_handle = NULL;

//     ESP_LOGI(TAG, "Initialize I2C master bus");

//     i2c_master_bus_config_t i2c_mst_config = {
//         .clk_source = I2C_CLK_SRC_DEFAULT,
//         .i2c_port = I2C_NUM,
//         .scl_io_num = GPIO_PIN_NUM_I2C_SCL,
//         .sda_io_num = GPIO_PIN_NUM_I2C_SDA,
//         .glitch_ignore_cnt = 7,
//         .flags.enable_internal_pullup = true,
//     };

//     ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &i2c_bus_handle));

//     ESP_LOGI(TAG, "Initialize touch panel IO");

//     const esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG();
//     ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(i2c_bus_handle, &tp_io_config, &tp_io_handle));

//     esp_lcd_touch_config_t tp_cfg = {
//         .x_max = TOUCH_H_RES,
//         .y_max = TOUCH_V_RES,
//         .rst_gpio_num = -1,
//         .int_gpio_num = -1,
//         .flags = {
//             .swap_xy = 1,
//             .mirror_x = 1,
//             .mirror_y = 0,
//         },
//     };

//     ESP_LOGI(TAG, "Initialize touch controller CST816S");
//     ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_cst816s(tp_io_handle, &tp_cfg, &touch_handle));

//     ESP_LOGI(TAG, "Touch controller initialized");
// }

esp_err_t lvgl_init(void)
{
    /* Initialize LVGL */
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,       /* LVGL task priority */
        .task_stack = 1024 * 24,  /* LVGL task stack size */
        .task_affinity = -1,      /* LVGL task pinned to core (-1 is no affinity) */
        .task_max_sleep_ms = 500, /* Maximum sleep in LVGL task */
        .timer_period_ms = 5      /* LVGL timer tick period in ms */
    };
    ESP_RETURN_ON_ERROR(lvgl_port_init(&lvgl_cfg), TAG, "LVGL port initialization failed");

    /* Add LCD screen */
    ESP_LOGD(TAG, "Add LCD screen");
    const lvgl_port_display_cfg_t disp_cfg = {
        // .io_handle = NULL,
        // .control_handle = NULL,
        .panel_handle = panel_handle,
        .buffer_size = LVGL_BUFFER_SIZE,
        .double_buffer = false,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .monochrome = false,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = false,
            .buff_spiram = false,
            .full_refresh = false,
            .swap_bytes = false,
            .direct_mode = true,
        }};

    // Initialize RGB-specific configuration
    lvgl_port_display_rgb_cfg_t rgb_cfg = {
        .flags = {
            .bb_mode = true,
            .avoid_tearing = true,
        }};
    // lvgl_disp = lvgl_port_add_disp(&disp_cfg);
    lvgl_disp = lvgl_port_add_disp_rgb(&disp_cfg, &rgb_cfg);

    /* Add touch input (for selected screen) */
    // const lvgl_port_touch_cfg_t touch_cfg = {
    //     .disp = lvgl_disp,
    //     .handle = touch_handle,
    // };
    // lvgl_touch_indev = lvgl_port_add_touch(&touch_cfg);

    return ESP_OK;
}

// void bsp_brightness_init(void)
// {
//     ESP_LOGI(TAG, "Initialize backlight");

//     gpio_set_direction(PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);
//     gpio_set_level(PIN_NUM_BK_LIGHT, 1);

//     ledc_timer_config_t ledc_timer = {
//         .speed_mode = LCD_BL_LEDC_MODE,
//         .timer_num = LCD_BL_LEDC_TIMER,
//         .duty_resolution = LCD_BL_LEDC_DUTY_RES,
//         .freq_hz = LCD_BL_LEDC_FREQUENCY,
//         .clk_cfg = LEDC_AUTO_CLK};
//     ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

//     ledc_channel_config_t ledc_channel = {
//         .speed_mode = LCD_BL_LEDC_MODE,
//         .channel = LCD_BL_LEDC_CHANNEL,
//         .timer_sel = LCD_BL_LEDC_TIMER,
//         .intr_type = LEDC_INTR_DISABLE,
//         .gpio_num = GPIO_PIN_NUM_BK_LIGHT,
//         .duty = 0,
//         .hpoint = 0};
//     ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
// }

// void bsp_brightness_set_level(uint8_t level)
// {
//     if (level > 100)
//     {
//         ESP_LOGE(TAG, "Brightness out of range");
//         return;
//     }

//     uint32_t duty = (level * (LCD_BL_LEDC_DUTY - 1)) / 100;
//     ESP_ERROR_CHECK(ledc_set_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL, duty));
//     ESP_ERROR_CHECK(ledc_update_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL));

//     ESP_LOGI(TAG, "Brightness set to %d%%", level);
// }
/******************************* Turn on the screen backlight **************************************/
esp_err_t lcd_bl_on()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x24, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);

    // Pull the backlight pin high to light the screen backlight
    write_buf = 0x1E;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    return ESP_OK;
}

/******************************* Turn off the screen backlight **************************************/
esp_err_t lcd_bl_off()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x24, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);

    // Turn off the screen backlight by pulling the backlight pin low
    write_buf = 0x1A;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    return ESP_OK;
}
