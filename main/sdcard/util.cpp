#include "util.h"
#include <dirent.h>
#include <sys/stat.h>
#include <cstring>
#include "esp_log.h"
#include "../de1/profile/profile.h"

static const char *TAG = "sd_card_util";

sdmmc_card_t *card;
const char mount_point[] = MOUNT_POINT;

// By default, SD card frequency is initialized to SDMMC_FREQ_DEFAULT (20MHz)
// For setting a specific frequency, use host.max_freq_khz (range 400kHz - 20MHz for SDSPI)
// Example: for fixed frequency of 10MHz, use host.max_freq_khz = 10000;
sdmmc_host_t host = SDSPI_HOST_DEFAULT();

esp_err_t write_file(const char *path, char *data)
{
    ESP_LOGW(TAG, "Opening file %s", path);
    FILE *f = fopen(path, "w");
    if (f == NULL)
    {
        // Failed to open file for writing
        ESP_LOGW(TAG, "Failed to open file for writing");
        return ESP_FAIL;
    }
    // Write data to file
    fprintf(f, data);
    fclose(f);

    // File written
    ESP_LOGW(TAG, "File written");

    return ESP_OK;
}

char *read_file_to_string(const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (!file)
    {
        ESP_LOGE(TAG, "Failed to open file: %s\n", filename);
        return NULL;
    }

    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    // Allocate memory for file content + null terminator
    char *buffer = static_cast<char*>(heap_caps_malloc(file_size + 1, MALLOC_CAP_SPIRAM));
    if (!buffer)
    {
        fclose(file);
        return NULL;
    }

    // Read file content
    size_t bytes_read = fread(buffer, 1, file_size, file);
    buffer[bytes_read] = '\0'; // Null terminate

    fclose(file);
    return buffer;
}

bool has_extension(const char *filename, const char *extension)
{
    if (filename == NULL || extension == NULL)
    {
        return false;
    }

    const char *dot = strrchr(filename, '.');
    if (dot == NULL)
    {
        return false;
    }

    // Case-insensitive comparison
    return strcasecmp(dot, extension) == 0;
}

static int count_files_in_dir(const char *path, const char *extension)
{
    DIR *dir = opendir(path);
    if (dir == NULL)
    {
        ESP_LOGE(TAG, "Failed to open directory %s", path);
        return ESP_FAIL;
    }

    struct dirent *entry;
    struct stat file_stat;
    char full_path[512];
    int count = 0;
    while ((entry = readdir(dir)) != NULL)
    {
        if (entry->d_name[0] == '.')
        {
            continue;
        }
        if (extension != NULL)
        {
            // Check if file has .json extension
            if (!has_extension(entry->d_name, extension))
            {
                continue;
            }
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        if (stat(full_path, &file_stat) == 0)
        {
            if (!S_ISDIR(file_stat.st_mode))
            {
                // ESP_LOGI(TAG, "[FILE] %s", entry->d_name);
                count++;
            }
        }
    }
    ESP_LOGI(TAG, "Directory: %s contains %d files", path, count);
    return count;
}

char **list_directory2(const char *path, const char *extension, int *file_count)
{
    DIR *dir = opendir(path);
    if (dir == NULL)
    {
        ESP_LOGE(TAG, "list_directory2 Failed to open directory %s", path);
        *file_count = 0;
        return NULL;
    }

    *file_count = count_files_in_dir(path, extension);
    if (*file_count == 0)
    {
        return NULL;
    }

    char **file_list = static_cast<char**>(heap_caps_calloc(*file_count, sizeof(char *), MALLOC_CAP_SPIRAM));
    if (!file_list)
    {
        ESP_LOGE(TAG, "list_directory2 can not allocate memory for profile name list");
        *file_count = 0;
        return NULL;
    }

    struct dirent *entry;
    struct stat file_stat;
    char full_path[512];
    int entry_count = 0;
    while ((entry = readdir(dir)) != NULL && entry_count < *file_count)
    {
        if (entry->d_name[0] == '.')
        {
            continue;
        }
        if (extension != NULL)
        {
            // Check if file has .json extension
            if (!has_extension(entry->d_name, extension))
            {
                continue;
            }
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        if (stat(full_path, &file_stat) == 0)
        {
            if (!S_ISDIR(file_stat.st_mode))
            {
                // ESP_LOGI(TAG, "[FILE] %s", entry->d_name);
                // esp_err_t ret = filename_cb(entry->d_name);
                // if (ret != ESP_OK)
                // {
                //     ESP_LOGE(TAG, "handling filename failed. Stop reading directory.");
                //     return ret;
                // }
                file_list[entry_count] = static_cast<char*>(heap_caps_calloc(strlen(entry->d_name) + 1, sizeof(char), MALLOC_CAP_SPIRAM));
                strcpy(file_list[entry_count], entry->d_name);
                entry_count++;
            }
        }
    }
    return file_list;
}

esp_err_t list_directory(const char *path, const char *extension, esp_err_t filename_cb(char *filename))
{
    DIR *dir = opendir(path);
    if (dir == NULL)
    {
        ESP_LOGE(TAG, "Failed to open directory %s", path);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "list_directory - Listing directory: %s", path);

    struct dirent *entry;
    struct stat file_stat;
    char full_path[512];

    while ((entry = readdir(dir)) != NULL)
    {
        if (entry->d_name[0] == '.')
        {
            continue;
        }
        if (extension != NULL)
        {
            // Check if file has .json extension
            if (!has_extension(entry->d_name, extension))
            {
                continue;
            }
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        if (stat(full_path, &file_stat) == 0)
        {
            if (!S_ISDIR(file_stat.st_mode))
            {
                // ESP_LOGI(TAG, "[FILE] %s", entry->d_name);
                esp_err_t ret = filename_cb(entry->d_name);
                if (ret != ESP_OK)
                {
                    ESP_LOGE(TAG, "handling filename failed. Stop reading directory.");
                    return ret;
                }
            }
        }
    }
    return ESP_OK;
}

/**
 * @brief i2c master initialization
 */
// esp_err_t i2c_master_init(void)
// {
//     int i2c_master_port = I2C_MASTER_NUM;

//     // Configure I2C parameters
//     i2c_config_t conf = {
//         .mode = I2C_MODE_MASTER,                // Set to master mode
//         .sda_io_num = I2C_MASTER_SDA_IO,        // Set SDA pin
//         .scl_io_num = I2C_MASTER_SCL_IO,        // Set SCL pin
//         .sda_pullup_en = GPIO_PULLUP_ENABLE,    // Enable SDA pull-up
//         .scl_pullup_en = GPIO_PULLUP_ENABLE,    // Enable SCL pull-up
//         .master.clk_speed = I2C_MASTER_FREQ_HZ, // Set I2C clock speed
//     };

//     // Apply I2C configuration
//     i2c_param_config(i2c_master_port, &conf);

//     // Install I2C driver
//     return i2c_driver_install(i2c_master_port, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
// }

esp_err_t sd_card_init()
{
    esp_err_t ret;
    // Initialize I2C
    // ESP_ERROR_CHECK(i2c_master_init());

    ESP_LOGI(TAG, "Activate SD Card CS");

    // Control CH422G to pull down the CS pin of the SD
    // 00001110 = 0x0E, pull PIN4 to LOW, backlight on (PIN2 HIGH), Touch Reset disabled (PIN1 high), USB stays enabled (PIN5 low)
    uint8_t write_buf = 0x0E;
    ret = i2c_master_write_to_device(static_cast<i2c_port_t>(I2C_MASTER_NUM), 0x38, &write_buf, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "i2c_master_write_to_device 0x38, value %02X OK", write_buf);
    }
    else
    {
        ESP_LOGE(TAG, "i2c_master_write_to_device 0x38 %02X FAILED", write_buf);
        return ESP_FAIL;
    }

    // Options for mounting the filesystem
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        // .format_if_mount_failed = true, // If mount fails, format the card
        .format_if_mount_failed = false,  // If mount fails, do not format card
        .max_files = 5,                   // Maximum number of files
        .allocation_unit_size = 16 * 1024 // Set allocation unit size
    };

    // Initializing SD card
    ESP_LOGW(TAG, "Initializing SD card");

    // Configure SPI bus for SD card configuration
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = GPIO_PIN_MOSI, // Set MOSI pin
        .miso_io_num = GPIO_PIN_MISO, // Set MISO pin
        .sclk_io_num = GPIO_PIN_CLK,  // Set SCLK pin
        .quadwp_io_num = -1,          // Not used
        .quadhd_io_num = -1,          // Not used
        .max_transfer_sz = 4000,      // Maximum transfer size
    };
    // Initialize SPI bus
    ret = spi_bus_initialize(static_cast<spi_host_device_t>(host.slot), &bus_cfg, SDSPI_DEFAULT_DMA);
    if (ret != ESP_OK)
    {
        // Failed to initialize bus
        ESP_LOGW(TAG, "Failed to initialize bus.");
        return ESP_FAIL;
    }

    // Configure SD card slot
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = static_cast<gpio_num_t>(GPIO_PIN_CS); // Set CS pin. Note: GPIO_PIN_CS is -1 because CS is activated via CH422G GPIO extender.
    slot_config.host_id = static_cast<spi_host_device_t>(host.slot);   // Set host ID

    // Mounting filesystem
    ESP_LOGW(TAG, "Mounting filesystem");
    ret = esp_vfs_fat_sdspi_mount(mount_point, &host, &slot_config, &mount_config, &card);

    if (ret != ESP_OK)
    {
        if (ret == ESP_FAIL)
        {
            // Failed to mount filesystem
            ESP_LOGW(TAG, "Failed to mount filesystem. "
                          "If you want the card to be formatted, set the CONFIG_EXAMPLE_FORMAT_IF_MOUNT_FAILED menuconfig option.");
        }
        else
        {
            // Failed to initialize the card
            ESP_LOGW(TAG, "Failed to initialize the card (%s). "
                          "Make sure SD card lines have pull-up resistors in place.",
                     esp_err_to_name(ret));
        }
        return ESP_FAIL;
    }

    // Filesystem mounted
    ESP_LOGW(TAG, "Filesystem mounted");
    return ESP_OK;
}

esp_err_t close_sdcard()
{
    // All done, unmount partition and disable SPI peripheral
    esp_vfs_fat_sdcard_unmount(mount_point, card);
    ESP_LOGW(TAG, "Card unmounted");

    // Deinitialize the SPI bus after all devices are removed
    spi_bus_free(static_cast<spi_host_device_t>(host.slot));
    return ESP_OK;
}
