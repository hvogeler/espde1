#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#include "../profile/profile_content.h"

    /**
     * @brief DE1 shot information structure for real-time brewing data
     *
     * This packed structure contains real-time telemetry data from the DE1 espresso
     * machine during shot execution. It includes both actual measured values and
     * target setpoint values for all key brewing parameters. The structure is
     * received via BLE notifications during active brewing.
     *
     * @note This structure uses packed attribute for direct BLE reception
     * @note Different fields use various scaling factors for optimal precision
     */
    typedef struct __attribute__((packed))
    {
        uint16_t timer;             /**< Shot timer (v => Math.round(100 * (v / (herz * 2))), herz = 50) */
        uint16_t group_pressure;    /**< Actual group pressure (v => v / 4096, in bar) */
        uint16_t group_flow;        /**< Actual group flow rate (v => v / 4096, in ml/s) */
        uint16_t mix_temp;          /**< Actual mix temperature (v => v / 256, in °C) */
        uint8_t head_temp_1;        /**< Head temperature integer part (whole degrees °C) */
        uint8_t head_temp_2;        /**< Head temperature fractional part 1 (1/256 °C precision) */
        uint8_t head_temp_3;        /**< Head temperature fractional part 2 (1/65536 °C precision) */
        uint16_t set_mix_temp;      /**< Target mix temperature (v => v / 256, in °C) */
        uint16_t set_head_temp;     /**< Target head temperature (v => v / 256, in °C) */
        uint8_t set_group_pressure; /**< Target group pressure (v = v / 16, in bar) */
        uint8_t set_group_flow;     /**< Target group flow rate (v = v / 16, in ml/s) */
        uint8_t frame_number;       /**< Current frame number being executed */
        uint8_t steam_temp;         /**< Steam temperature (in °C) */
    } de1_shot_info_t;

    //==============================================================================
    // Core Shot Info Functions
    //==============================================================================

    /**
     * @brief Get a human-readable string representation of the shot info
     *
     * Creates a formatted string showing all the shot information parameters
     * in a readable format with appropriate units. Useful for debugging,
     * logging, and user interface display during shot execution.
     *
     * @param shot_info Pointer to the shot info structure to format
     * @return Pointer to a static string buffer containing the formatted shot data
     * @warning The returned string is stored in a static buffer and will be
     *          overwritten on subsequent calls to this function
     * @note The returned string includes decoded values with proper units
     */
    char *de1_shot_info_print(de1_shot_info_t *shot_info);

    //==============================================================================
    // Head Temperature Access (High-Precision Multi-Byte)
    //==============================================================================

    /**
     * @brief Get the high-precision head temperature
     *
     * Reconstructs a high-precision temperature value from three 8-bit components
     * that together provide sub-degree precision. The temperature is calculated as:
     * temp = head_temp_1 + head_temp_2/256 + head_temp_3/65536
     *
     * This provides approximately 0.000015°C precision (1/65536) with a range
     * of 0°C to ~255.996°C.
     *
     * @param shot Pointer to the shot info structure
     * @return Head temperature in degrees Celsius with high precision
     * @note Formula: temp = head_temp_1 + head_temp_2/256.0 + head_temp_3/65536.0
     * @note Maximum precision: ~0.000015°C (1/65536)
     * @note Range: 0.0°C to 255.996°C
     */
    double si_get_head_temp(de1_shot_info_t *shot);

    /**
     * @brief Set the high-precision head temperature
     *
     * Decomposes a high-precision temperature value into three 8-bit components
     * for maximum precision storage:
     * - head_temp_1: Integer part (whole degrees)
     * - head_temp_2: First fractional part (1/256 precision)
     * - head_temp_3: Second fractional part (1/65536 precision)
     *
     * @param shot Pointer to the shot info structure
     * @param temp Temperature value to set (in °C)
     * @pre temp should be in range [0.0, 255.996]
     * @post Values outside range will be clamped to valid limits
     * @note Provides ~0.000015°C precision through 3-byte decomposition
     * @note Automatically clamps input to valid range [0.0, 255.996°C]
     */
    void si_set_head_temp(de1_shot_info_t *shot, double temp);

    //==============================================================================
    // Timer Access
    //==============================================================================

    /**
     * @brief Get the shot timer value
     *
     * Retrieves the shot timer value, automatically converting from the internal
     * representation. The conversion uses: round(100 * timer_raw / (HERZ * 2))
     * where HERZ = 50, effectively: round(timer_raw * 100 / 100) = timer_raw.
     *
     * @param shot Pointer to the shot info structure
     * @return Shot timer value (implementation-specific units)
     * @note Uses endianness conversion (ntohs) for BLE data
     * @note Conversion: round(100 * timer_raw / (HERZ * 2)) where HERZ=50
     */
    double si_get_timer(de1_shot_info_t *shot);

    /**
     * @brief Set the shot timer value
     *
     * Sets the shot timer value, automatically converting to the internal
     * representation using: timer_raw = timer_value * HERZ * 2 / 100
     * where HERZ = 50.
     *
     * @param shot Pointer to the shot info structure
     * @param v Timer value in implementation-specific units
     * @note Uses endianness conversion (htons) for BLE data
     * @note Conversion: timer_raw = v * HERZ * 2 / 100 where HERZ=50
     */
    void si_set_timer(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Group Pressure Access (Actual)
    //==============================================================================

    /**
     * @brief Get the actual group pressure
     *
     * Retrieves the measured group pressure, automatically converting from the
     * internal representation (divide by 4096) to bar.
     *
     * @param shot Pointer to the shot info structure
     * @return Actual group pressure in bar
     * @note High precision measurement with 12-bit resolution
     */
    double si_get_group_pressure(de1_shot_info_t *shot);

    /**
     * @brief Set the actual group pressure
     *
     * Sets the measured group pressure value, automatically converting to the
     * internal representation (multiply by 4096).
     *
     * @param shot Pointer to the shot info structure
     * @param v Actual group pressure in bar
     * @note This is typically set by measurement, not manual control
     */
    void si_set_group_pressure(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Group Flow Access (Actual)
    //==============================================================================

    /**
     * @brief Get the actual group flow rate
     *
     * Retrieves the measured group flow rate, automatically converting from the
     * internal representation (divide by 4096) to ml/s.
     *
     * @param shot Pointer to the shot info structure
     * @return Actual group flow rate in ml/s
     * @note High precision measurement with 12-bit resolution
     */
    double si_get_group_flow(de1_shot_info_t *shot);

    /**
     * @brief Set the actual group flow rate
     *
     * Sets the measured group flow rate value, automatically converting to the
     * internal representation (multiply by 4096).
     *
     * @param shot Pointer to the shot info structure
     * @param v Actual group flow rate in ml/s
     * @note This is typically set by measurement, not manual control
     */
    void si_set_group_flow(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Mix Temperature Access (Actual)
    //==============================================================================

    /**
     * @brief Get the actual mix temperature
     *
     * Retrieves the measured water mix temperature, automatically converting
     * from the internal representation (divide by 256) to degrees Celsius.
     *
     * @param shot Pointer to the shot info structure
     * @return Actual mix temperature in degrees Celsius
     * @note Mix temperature is the final water temperature after mixing
     */
    double si_get_mix_temp(de1_shot_info_t *shot);

    /**
     * @brief Set the actual mix temperature
     *
     * Sets the measured mix temperature value, automatically converting to the
     * internal representation (multiply by 256).
     *
     * @param shot Pointer to the shot info structure
     * @param v Actual mix temperature in degrees Celsius
     * @note This is typically set by measurement, not manual control
     */
    void si_set_mix_temp(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Mix Temperature Setpoint Access
    //==============================================================================

    /**
     * @brief Get the target mix temperature setpoint
     *
     * Retrieves the target mix temperature setpoint, automatically converting
     * from the internal representation (divide by 256) to degrees Celsius.
     *
     * @param shot Pointer to the shot info structure
     * @return Target mix temperature setpoint in degrees Celsius
     */
    double si_get_set_mix_temp(de1_shot_info_t *shot);

    /**
     * @brief Set the target mix temperature setpoint
     *
     * Sets the target mix temperature setpoint, automatically converting to the
     * internal representation (multiply by 256).
     *
     * @param shot Pointer to the shot info structure
     * @param v Target mix temperature setpoint in degrees Celsius
     * @note This is the desired water temperature for brewing
     */
    void si_set_set_mix_temp(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Head Temperature Setpoint Access
    //==============================================================================

    /**
     * @brief Get the target head temperature setpoint
     *
     * Retrieves the target head temperature setpoint, automatically converting
     * from the internal representation (divide by 256) to degrees Celsius.
     *
     * @param shot Pointer to the shot info structure
     * @return Target head temperature setpoint in degrees Celsius
     */
    double si_get_set_head_temp(de1_shot_info_t *shot);

    /**
     * @brief Set the target head temperature setpoint
     *
     * Sets the target head temperature setpoint, automatically converting to the
     * internal representation (multiply by 256).
     *
     * @param shot Pointer to the shot info structure
     * @param v Target head temperature setpoint in degrees Celsius
     * @note This controls the group head heating element
     */
    void si_set_set_head_temp(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Group Pressure Setpoint Access
    //==============================================================================

    /**
     * @brief Get the target group pressure setpoint
     *
     * Retrieves the target group pressure setpoint, automatically converting
     * from the internal representation (divide by 16) to bar.
     *
     * @param shot Pointer to the shot info structure
     * @return Target group pressure setpoint in bar
     */
    double si_get_set_group_pressure(de1_shot_info_t *shot);

    /**
     * @brief Set the target group pressure setpoint
     *
     * Sets the target group pressure setpoint, automatically converting to the
     * internal representation (multiply by 16).
     *
     * @param shot Pointer to the shot info structure
     * @param v Target group pressure setpoint in bar
     * @note This is the desired brewing pressure from the current frame
     */
    void si_set_set_group_pressure(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Group Flow Setpoint Access
    //==============================================================================

    /**
     * @brief Get the target group flow rate setpoint
     *
     * Retrieves the target group flow rate setpoint, automatically converting
     * from the internal representation (divide by 16) to ml/s.
     *
     * @param shot Pointer to the shot info structure
     * @return Target group flow rate setpoint in ml/s
     */
    double si_get_set_group_flow(de1_shot_info_t *shot);

    /**
     * @brief Set the target group flow rate setpoint
     *
     * Sets the target group flow rate setpoint, automatically converting to the
     * internal representation (multiply by 16).
     *
     * @param shot Pointer to the shot info structure
     * @param v Target group flow rate setpoint in ml/s
     * @note This is the desired flow rate from the current frame
     */
    void si_set_set_group_flow(de1_shot_info_t *shot, double v);

    //==============================================================================
    // Frame Number Access
    //==============================================================================

    /**
     * @brief Get the current frame number
     *
     * Retrieves the frame number currently being executed by the DE1.
     *
     * @param shot Pointer to the shot info structure
     * @return Current frame number (0-based index)
     * @note Frame number indicates which step in the shot profile is active
     */
    uint8_t si_get_frame_number(de1_shot_info_t *shot);

    /**
     * @brief Set the current frame number
     *
     * Sets the frame number currently being executed.
     *
     * @param shot Pointer to the shot info structure
     * @param frame_no Frame number to set (0-based index)
     * @note This indicates which step in the shot profile is active
     */
    void si_set_frame_number(de1_shot_info_t *shot, uint8_t frame_no);

    //==============================================================================
    // Steam Temperature Access
    //==============================================================================

    /**
     * @brief Get the steam temperature
     *
     * Retrieves the current steam system temperature.
     *
     * @param shot Pointer to the shot info structure
     * @return Steam temperature in degrees Celsius
     * @note Steam temperature is used for milk steaming operations
     */
    uint8_t si_get_steam_temp(de1_shot_info_t *shot);

    /**
     * @brief Set the steam temperature
     *
     * Sets the steam system temperature value.
     *
     * @param shot Pointer to the shot info structure
     * @param temp Steam temperature in degrees Celsius
     * @note Steam temperature affects milk steaming performance
     */
    void si_set_steam_temp(de1_shot_info_t *shot, uint8_t temp);

#ifdef __cplusplus
}
#endif