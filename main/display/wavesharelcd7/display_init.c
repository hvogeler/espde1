#include "display_init.h"
#include <string.h>
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "driver/i2c.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_check.h"
#include "../../hardware.h"

#define LVGL_PORT_LCD_RGB_BUFFER_NUMS (2)
#define LVGL_PORT_FULL_REFRESH (0)
#define LVGL_PORT_DIRECT_MODE (0)
#define LVGL_PORT_BUFFER_HEIGHT 20
#define LVGL_BUFFER_SIZE (LCD_H_RES * LVGL_PORT_BUFFER_HEIGHT)

static const char *TAG = "display";

// Global variables

// Hardware handles
static esp_lcd_panel_handle_t panel_handle;
static esp_lcd_touch_handle_t touch_handle;
// static i2c_master_bus_handle_t i2c_bus_handle;
// static i2c_master_dev_handle_t device_0x24_handle;

/* LVGL display and touch */
static lv_display_t *lvgl_disp = NULL;
static lv_indev_t *lvgl_touch_indev = NULL;

// #include "driver/i2c_master.h"
#include "driver/i2c.h"

// This app needs to use the old i2c driver because some library (presumably gt911) is using it.
// As soon as there might be an update to that library, we can switch.

// static i2c_master_bus_handle_t i2c_bus_handle;
// esp_err_t add_device_0x24(void)
// {
//     i2c_device_config_t dev_cfg = {
//         .dev_addr_length = I2C_ADDR_BIT_LEN_7,
//         .device_address = 0x24,
//         .scl_speed_hz = I2C_MASTER_FREQ_HZ,
//     };

//     return i2c_master_bus_add_device(i2c_bus_handle, &dev_cfg, &device_0x24_handle);
// }
// static esp_err_t i2c_master_init(void)
// {
//     // Configure I2C master bus
//     i2c_master_bus_config_t i2c_mst_config = {
//         .clk_source = I2C_CLK_SRC_DEFAULT,
//         .i2c_port = I2C_MASTER_NUM,
//         .scl_io_num = I2C_MASTER_SCL_IO,
//         .sda_io_num = I2C_MASTER_SDA_IO,
//         .glitch_ignore_cnt = 7,
//         .flags.enable_internal_pullup = true, // Replaces GPIO_PULLUP_ENABLE
//     };
//     add_device_0x24();
//     // Create and configure the I2C master bus
//     return i2c_new_master_bus(&i2c_mst_config, &i2c_bus_handle);
// }

static esp_err_t i2c_master_init(void)
{
    int i2c_master_port = I2C_MASTER_NUM;

    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    // Configure I2C parameters
    i2c_param_config(i2c_master_port, &i2c_conf);

    // Install I2C driver
    return i2c_driver_install(i2c_master_port, i2c_conf.mode, 0, 0, 0);
}

// GPIO initialization
void gpio_init(void)
{
    // Zero-initialize the config structure
    gpio_config_t io_conf = {};
    // Disable interrupt
    io_conf.intr_type = GPIO_INTR_DISABLE;
    // Bit mask of the pins, use GPIO4 here
    io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;
    // Set as input mode
    io_conf.mode = GPIO_MODE_OUTPUT;

    gpio_config(&io_conf);
}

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

    ESP_LOGI(TAG, "Display initialized");
}

// bool check_device_exists(uint8_t addr) {
//     printf("Checking if device 0x%02X exists...\n", addr);

//     esp_err_t ret = i2c_master_write_to_device(I2C_MASTER_NUM, addr, NULL, 0,
//                                               100 / portTICK_PERIOD_MS);

//     if (ret == ESP_OK) {
//         printf("Device 0x%02X found\n", addr);
//         return true;
//     } else {
//         printf("Device 0x%02X not found: %s\n", addr, esp_err_to_name(ret));
//         return false;
//     }
// }

// set all EXIO pins of the GPIO Extender to OUTPUT
// CH422G configuration register is at i2c address 0x24
// CH422G EXIO command register is at i2c address 0x38
// Bits of 0x38 correspond to EXIO pins:
// EXIO PIN 0: not used, set LOW
// EXIO PIN 1: Touch Reset. To reset, pull LOW.
// EXIO PIN 2: LCD Backlight. HIGH = ON, LOW = OFF
// EXIO PIN 3: LCD Reset. LOW = reset. 
// EXIO PIN 4: TF Card SPI CS. LOW = CS active
// EXIO PIN 5: USB/CAN switch. LOW = USB
// EXIO PIN 6: not used, set LOW
// EXIO PIN 7: not used, set LOW
//
void init_ch422()
{
    ESP_LOGI(TAG, "Set CH422G EXIO pins to OUTPUT");
    uint8_t write_buf = 0x01;
    esp_err_t ret = i2c_master_write_to_device(I2C_MASTER_NUM, 0x24, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "i2c_master_write_to_device 0x24, value %02X OK", write_buf);
    }
    else
    {
        ESP_LOGE(TAG, "i2c_master_write_to_device 0x24 %02X FAILED", write_buf);
        return;
    }
}

// Reset the touch screen
void waveshare_esp32_s3_touch_reset()
{
    vTaskDelay(pdMS_TO_TICKS(100));
    init_ch422();

    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "Reset Touch LCD GT911 chip");

    // 00011100 = 0x1C, pull pin 1 to low, backlight on (PIN2 HIGH) and TFCard disabled (PIN4 high), USB stays enabled (PIN5 low)
    uint8_t write_buf = 0x1C;
    esp_err_t ret = i2c_master_write_to_device(I2C_MASTER_NUM, 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "i2c_master_write_to_device 0x38, value %02X OK", write_buf);
    }
    else
    {
        ESP_LOGE(TAG, "i2c_master_write_to_device 0x38 %02X FAILED", write_buf);
        return;
    }

    // 00011110 = 0x1E, pull pin 1 to high, backlight on (PIN2 HIGH) and TFCard disabled (PIN4 high), USB stays enabled (PIN5 low)
    vTaskDelay(pdMS_TO_TICKS(100));
    write_buf = 0x1E;
    ret = i2c_master_write_to_device(I2C_MASTER_NUM, 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "i2c_master_write_to_device 0x38, value %02X OK", write_buf);
    }
    else
    {
        ESP_LOGE(TAG, "i2c_master_write_to_device 0x38 %02X FAILED", write_buf);
        return;
    }

    // i2c_master_transmit(device_0x24_handle, &write_buf, 1, I2C_MASTER_TIMEOUT_MS);
    // i2c_master_transmit(device_0x24_handle, &write_buf, 1, I2C_MASTER_TIMEOUT_MS);
    vTaskDelay(pdMS_TO_TICKS(100));
}

void touch_init(void)
{
    esp_lcd_panel_io_handle_t tp_io_handle = NULL;

    ESP_LOGI(TAG, "Initialize I2C master bus");

    ESP_ERROR_CHECK(i2c_master_init());
    gpio_init();

    ESP_LOGI(TAG, "Initialize touch panel IO");

    // This reset somehow fails intermittently and causes touch init to not do all its steps
    waveshare_esp32_s3_touch_reset();

    const esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG(); // Configure I2C for GT911 touch controller

    ESP_LOGI(TAG, "Initialize I2C panel IO");                                                                          // Log I2C panel I/O initialization
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_MASTER_NUM, &tp_io_config, &tp_io_handle)); // Create new I2C panel I/O

    esp_lcd_touch_config_t tp_cfg = {
        .x_max = LCD_H_RES,
        .y_max = LCD_V_RES,
        .rst_gpio_num = PIN_NUM_TOUCH_RST,
        .int_gpio_num = PIN_NUM_TOUCH_INT,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };

    ESP_LOGI(TAG, "Initialize touch controller gt911");
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(tp_io_handle, &tp_cfg, &touch_handle)); // Create new I2C GT911 touch controller

    ESP_LOGI(TAG, "Touch controller initialized");
}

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
    const lvgl_port_touch_cfg_t touch_cfg = {
        .disp = lvgl_disp,
        .handle = touch_handle,
    };
    lvgl_touch_indev = lvgl_port_add_touch(&touch_cfg);

    return ESP_OK;
}

/******************************* Turn on the screen backlight **************************************/
esp_err_t lcd_bl_on()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x24, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    // i2c_master_transmit(device_0x24_handle, &write_buf, 1, I2C_MASTER_TIMEOUT_MS);

    // Pull the backlight pin high to light the screen backlight
    write_buf = 0x1E;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    // i2c_master_transmit(device_0x24_handle, &write_buf, 1, I2C_MASTER_TIMEOUT_MS);

    return ESP_OK;
}

/******************************* Turn off the screen backlight **************************************/
esp_err_t lcd_bl_off()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x24, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    // i2c_master_transmit(device_0x24_handle, &write_buf, 1, I2C_MASTER_TIMEOUT_MS);

    // Turn off the screen backlight by pulling the backlight pin low
    write_buf = 0x1A;
    i2c_master_write_to_device(I2C_MASTER_NUM, 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    // i2c_master_transmit(device_0x24_handle, &write_buf, 1, I2C_MASTER_TIMEOUT_MS);

    return ESP_OK;
}
