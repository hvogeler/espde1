#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#include "../profile/profile_content.h"

    /**
     * @brief Flags for DE1 shot frame configuration
     *
     * These flags control various aspects of the espresso shot frame behavior
     * including pressure/flow control, comparison operations, temperature mixing,
     * interpolation, and limit enforcement.
     */
    typedef enum flags_enum
    {
        FLAG_CTRLF = (1 << 0),        /**< Are we in Pressure or Flow priority mode? */
        FLAG_DO_COMPARE = (1 << 1),   /**< Do a compare, early exit current frame if compare true */
        FLAG_DC_GT = (1 << 2),        /**< If we are doing a compare, then 0 = less than, 1 = greater than */
        FLAG_DC_COMPF = (1 << 3),     /**< Compare Pressure or Flow? */
        FLAG_T_MIX_TEMP = (1 << 4),   /**< Disable shower head temperature compensation. Target Mix Temp instead */
        FLAG_INTERPOLATE = (1 << 5),  /**< Hard jump to target value, or ramp? */
        FLAG_IGNORE_LIMIT = (1 << 6), /**< Ignore minimum pressure and max flow settings */
    } flags_t;

    /**
     * @brief DE1 shot frame structure for espresso brewing control
     *
     * This packed structure defines a single frame in the DE1 espresso machine's
     * shot profile. Each frame contains parameters for pressure, flow, temperature,
     * timing, and volume control during the brewing process.
     */
    typedef struct __attribute__((packed))
    {
        uint8_t frame_to_write; /**< Frame number to write */
        uint8_t frame_flag;     /**< Frame flags (see flags_t enum) */
        uint8_t set_val;        /**< Target value: pressure or flow rate (v = v / 16) */
        uint8_t temp;           /**< Target temperature (v = v / 2) */
        uint8_t frame_len;      /**< Frame length (convertF817ToFloat) */
        uint8_t trigger_val;    /**< Trigger value (v = v / 16) */
        uint16_t max_vol;       /**< Maximum volume (convertBottom10OfU10P0) */
    } de1_shot_frame_t;

    //==============================================================================
    // Core Frame Functions
    //==============================================================================

    /**
     * @brief Create a new DE1 shot frame from profile step
     *
     * Initializes a DE1 shot frame structure with values from a profile step.
     * Converts the profile step parameters to the appropriate DE1 frame format.
     *
     * @param frame Pointer to the shot frame structure to initialize
     * @param frame_number Frame number (0-based index in shot profile)
     * @param step Pointer to the profile step containing source parameters
     */
    void de1_shot_frame_new(de1_shot_frame_t *frame, uint8_t frame_number, profile_step_t *step);

    /**
     * @brief Send a shot frame to the DE1 espresso machine
     *
     * Transmits the shot frame data to the DE1 via BLE communication.
     * Handles the protocol-specific formatting and endianness conversion.
     *
     * @param frame Pointer to the shot frame to send
     */
    void de1_send_shot_frame(de1_shot_frame_t *frame);

    /**
     * @brief Get a human-readable string representation of the shot frame
     *
     * Creates a formatted string showing the frame's parameters in a readable format.
     * Useful for debugging and logging purposes.
     *
     * @param frame Pointer to the shot frame to format
     * @return Pointer to a static string buffer containing the formatted frame data
     * @warning The returned string is stored in a static buffer and will be
     *          overwritten on subsequent calls
     */
    char *de1_shot_frame_print(de1_shot_frame_t *frame);

    /**
     * @brief Get a hexadecimal representation of the shot frame
     *
     * Formats the frame data as a hexadecimal string for low-level debugging
     * and protocol analysis.
     *
     * @param frame Pointer to the shot frame to format
     * @param buf Buffer to store the hexadecimal string (must be large enough)
     */
    void de1_shot_frame_print_hex(de1_shot_frame_t *frame, char *buf);

    /**
     * @brief Create a null/empty shot frame
     *
     * Creates a shot frame with default/zero values, typically used as a
     * placeholder or to terminate a shot profile.
     *
     * @param frame_number Frame number for the null frame
     * @return Initialized null shot frame
     */
    de1_shot_frame_t makeNullFrame(uint8_t frame_number);

    //==============================================================================
    // Frame Number Access
    //==============================================================================

    /**
     * @brief Get the frame number
     *
     * @param self Pointer to the shot frame structure
     * @return Frame number (0-based index)
     */
    uint8_t sf_get_frame_to_write(de1_shot_frame_t *self);

    /**
     * @brief Set the frame number
     *
     * @param self Pointer to the shot frame structure
     * @param v Frame number to set (0-based index)
     */
    void sf_set_frame_to_write(de1_shot_frame_t *self, uint8_t v);

    //==============================================================================
    // Frame Flags Access
    //==============================================================================

    /**
     * @brief Set frame flags
     *
     * Sets the frame flags that control various aspects of the brewing behavior.
     * Use bitwise OR to combine multiple flags from the flags_t enum.
     *
     * @param self Pointer to the shot frame structure
     * @param flag Flag value (combination of flags_t enum values)
     */
    void sf_set_frame_flag(de1_shot_frame_t *self, uint8_t flag);

    //==============================================================================
    // Set Value (Pressure/Flow) Access
    //==============================================================================

    /**
     * @brief Get the set value (pressure or flow rate)
     *
     * Retrieves the target pressure or flow rate value, automatically converting
     * from the internal representation (divide by 16) to the actual value.
     *
     * @param self Pointer to the shot frame structure
     * @return Set value in appropriate units (bar for pressure, ml/s for flow)
     */
    double sf_get_set_val(de1_shot_frame_t *self);

    /**
     * @brief Set the target value (pressure or flow rate)
     *
     * Sets the target pressure or flow rate value, automatically converting
     * to the internal representation (multiply by 16).
     *
     * @param self Pointer to the shot frame structure
     * @param v Target value in appropriate units (bar for pressure, ml/s for flow)
     */
    void sf_set_set_val(de1_shot_frame_t *self, double v);

    //==============================================================================
    // Temperature Access
    //==============================================================================

    /**
     * @brief Get the target temperature
     *
     * Retrieves the target temperature, automatically converting from the
     * internal representation (divide by 2) to degrees Celsius.
     *
     * @param self Pointer to the shot frame structure
     * @return Temperature in degrees Celsius
     */
    double sf_get_temp(de1_shot_frame_t *self);

    /**
     * @brief Set the target temperature
     *
     * Sets the target temperature, automatically converting to the internal
     * representation (multiply by 2).
     *
     * @param self Pointer to the shot frame structure
     * @param v Temperature in degrees Celsius
     */
    void sf_set_temp(de1_shot_frame_t *self, double v);

    //==============================================================================
    // Frame Length Access
    //==============================================================================

    /**
     * @brief Get the frame length
     *
     * Retrieves the frame duration, converting from internal format using
     * convertF817ToFloat conversion.
     *
     * @param self Pointer to the shot frame structure
     * @return Frame length in seconds
     */
    double sf_get_frame_len(de1_shot_frame_t *self);

    /**
     * @brief Set the frame length
     *
     * Sets the frame duration, converting to internal format using
     * convertF817ToFloat conversion.
     *
     * @param self Pointer to the shot frame structure
     * @param v Frame length in seconds
     */
    void sf_set_frame_len(de1_shot_frame_t *self, double v);

    //==============================================================================
    // Trigger Value Access
    //==============================================================================

    /**
     * @brief Get the trigger value
     *
     * Retrieves the trigger value, automatically converting from the internal
     * representation (divide by 16).
     *
     * @param self Pointer to the shot frame structure
     * @return Trigger value in appropriate units
     */
    double sf_get_trigger_val(de1_shot_frame_t *self);

    /**
     * @brief Set the trigger value
     *
     * Sets the trigger value, automatically converting to the internal
     * representation (multiply by 16).
     *
     * @param self Pointer to the shot frame structure
     * @param v Trigger value in appropriate units
     */
    void sf_set_trigger_val(de1_shot_frame_t *self, double v);

    //==============================================================================
    // Maximum Volume Access
    //==============================================================================

    /**
     * @brief Get the maximum volume
     *
     * Retrieves the maximum volume setting for the frame.
     *
     * @param self Pointer to the shot frame structure
     * @return Maximum volume (using convertBottom10OfU10P0 format)
     */
    uint16_t sf_get_max_vol(de1_shot_frame_t *self);

    /**
     * @brief Set the maximum volume
     *
     * Sets the maximum volume setting for the frame.
     *
     * @param self Pointer to the shot frame structure
     * @param v Maximum volume (using convertBottom10OfU10P0 format)
     */
    void sf_set_max_vol(de1_shot_frame_t *self, uint16_t v);

#ifdef __cplusplus
}
#endif