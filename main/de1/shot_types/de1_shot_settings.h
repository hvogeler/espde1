#pragma once
#include <stdint.h>
#include "../profile_content.h"

typedef struct __attribute__((packed))
{
    uint8_t steam_settings;
    uint8_t target_steam_temp;
    uint8_t target_steam_length;
    uint8_t target_hot_water_temp;
    uint8_t target_hot_water_vol;
    uint8_t target_hot_water_length;
    uint8_t target_espresso_vol;
    uint16_t target_group_temp; // v => v / 256
} de1_shot_settings_t;

void de1_shot_settings_new(de1_shot_settings_t *settings);
void de1_send_shot_settings(de1_shot_settings_t *settings);
char *de1_shot_settings_print(de1_shot_settings_t *settings);

// =============================================================================
// GETTER FUNCTION DECLARATIONS
// =============================================================================

/**
 * @brief Get steam settings value
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Steam settings value, 0 if settings is NULL
 */
uint8_t shot_settings_get_steam_settings(const de1_shot_settings_t *settings);

/**
 * @brief Get target steam temperature
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target steam temperature, 0 if settings is NULL
 */
uint8_t shot_settings_get_target_steam_temp(const de1_shot_settings_t *settings);

/**
 * @brief Get target steam length
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target steam length, 0 if settings is NULL
 */
uint8_t shot_settings_get_target_steam_length(const de1_shot_settings_t *settings);

/**
 * @brief Get target hot water temperature
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target hot water temperature, 0 if settings is NULL
 */
uint8_t shot_settings_get_target_hot_water_temp(const de1_shot_settings_t *settings);

/**
 * @brief Get target hot water volume
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target hot water volume, 0 if settings is NULL
 */
uint8_t shot_settings_get_target_hot_water_vol(const de1_shot_settings_t *settings);

/**
 * @brief Get target hot water length
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target hot water length, 0 if settings is NULL
 */
uint8_t shot_settings_get_target_hot_water_length(const de1_shot_settings_t *settings);

/**
 * @brief Get target espresso volume
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target espresso volume, 0 if settings is NULL
 */
uint8_t shot_settings_get_target_espresso_vol(const de1_shot_settings_t *settings);

/**
 * @brief Get target group temperature
 * @param settings Pointer to de1_shot_settings_t structure
 * @return Target group temperature, 0 if settings is NULL
 */
double shot_settings_get_target_group_temp(const de1_shot_settings_t *settings);

// =============================================================================
// SETTER FUNCTION DECLARATIONS
// =============================================================================

/**
 * @brief Set steam settings value
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Steam settings value to set
 */
void shot_settings_set_steam_settings(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target steam temperature
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target steam temperature to set
 */
void shot_settings_set_target_steam_temp(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target steam length
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target steam length to set
 */
void shot_settings_set_target_steam_length(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target hot water temperature
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target hot water temperature to set
 */
void shot_settings_set_target_hot_water_temp(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target hot water volume
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target hot water volume to set
 */
void shot_settings_set_target_hot_water_vol(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target hot water length
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target hot water length to set
 */
void shot_settings_set_target_hot_water_length(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target espresso volume
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target espresso volume to set
 */
void shot_settings_set_target_espresso_vol(de1_shot_settings_t *settings, uint8_t value);

/**
 * @brief Set target group temperature
 * @param settings Pointer to de1_shot_settings_t structure
 * @param value Target group temperature to set
 */
void shot_settings_set_target_group_temp(de1_shot_settings_t *settings, double value);

// =============================================================================
// UTILITY FUNCTION DECLARATIONS
// =============================================================================

/**
 * @brief Initialize shot settings structure with default values (all zeros)
 * @param settings Pointer to de1_shot_settings_t structure to initialize
 */
void shot_settings_init(de1_shot_settings_t *settings);

/**
 * @brief Copy settings from source to destination structure
 * @param dest Pointer to destination de1_shot_settings_t structure
 * @param src Pointer to source de1_shot_settings_t structure
 */
void shot_settings_copy(de1_shot_settings_t *dest, const de1_shot_settings_t *src);
