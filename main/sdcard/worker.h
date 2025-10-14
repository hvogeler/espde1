#pragma once

#include <stdio.h>
// #include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

typedef enum
{
    READ,
    WRITE,
    LISTDIR,
} sd_command_id_t;

typedef struct
{
    sd_command_id_t command_id;
    void *params;
    SemaphoreHandle_t completion_sem;
} sd_command_t;

typedef enum
{
    BYTEARRAY,
    STRINGARRAY,
    ERRORMESSAGE,
} sd_response_type_t;

typedef struct
{
    sd_response_type_t response_type;
    void *data;
    unsigned int data_len;
} sd_response_t;

typedef struct
{
    char *path;
    char *extension;
} sd_list_dir_par_t;

typedef struct
{
    char *path;
    char *data;
    int data_len;
} sd_write_par_t;

typedef struct
{
    char *path;
} sd_read_par_t;

esp_err_t sd_worker_init(void);
esp_err_t worker_read(char *file_path, sd_response_t *sd_resp);
esp_err_t worker_write(char *file_path, void *data, int data_len, sd_response_t *sd_resp);
esp_err_t worker_list_dir(char *dir_path, sd_response_t *sd_resp);
