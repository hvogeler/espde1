#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#include "../profile/profile_content.h"

    /**
     * @brief DE1 shot description structure for espresso profile metadata
     *
     * This packed structure defines the overall parameters and constraints for
     * a complete espresso shot profile. It contains information about the number
     * of frames, preinfusion settings, and operational limits that apply to the
     * entire brewing sequence.
     *
     * @note BLE UUID: 0xA00F
     * @note This structure uses packed attribute for direct BLE transmission
     */
    typedef struct __attribute__((packed))
    {
        uint8_t header_v;            /**< Header version (always 1) */
        uint8_t no_frames;           /**< Total number of frames in the shot profile */
        uint8_t no_preinfuse_frames; /**< Number of preinfusion frames */
        uint8_t min_pressure;        /**< Minimum pressure limit (v = v / 16, in bar) */
        uint8_t max_flow;            /**< Maximum flow rate limit (v = v / 16, in ml/s) */
    } de1_shot_desc_t;

    //==============================================================================
    // Core Shot Description Functions
    //==============================================================================

    /**
     * @brief Send shot description to the DE1 espresso machine
     *
     * Transmits the shot description data to the DE1 via BLE communication
     * using the characteristic UUID 0xA00F. This must be sent before sending
     * the individual shot frames to establish the profile parameters.
     *
     * @param shot_desc Pointer to the shot description structure to send
     * @pre shot_desc must be properly initialized with valid values
     * @note Handles endianness conversion for BLE transmission
     */
    void de1_send_shot_desc(de1_shot_desc_t *shot_desc);

    /**
     * @brief Get a human-readable string representation of the shot description
     *
     * Creates a formatted string showing the shot description parameters in a
     * readable format. Useful for debugging, logging, and user interface display.
     *
     * @param shot_desc Pointer to the shot description structure to format
     * @return Pointer to a static string buffer containing the formatted description
     * @warning The returned string is stored in a static buffer and will be
     *          overwritten on subsequent calls to this function
     * @note The returned string includes decoded values (e.g., pressure in bar)
     */
    char *de1_shot_desc_print(de1_shot_desc_t *shot_desc);

    /**
     * @brief Initialize shot description structure with default values
     *
     * Sets up the shot description structure with safe default values.
     * The header version is set to 1, and other fields are initialized to zero.
     *
     * @param shot_desc Pointer to the shot description structure to initialize
     * @post shot_desc->header_v will be set to 1
     * @post All other fields will be set to 0
     */
    void shot_desc_init(de1_shot_desc_t *shot_desc);

    //==============================================================================
    // Frame Count Access
    //==============================================================================

    /**
     * @brief Get the total number of frames in the shot profile
     *
     * @param self Pointer to the shot description structure
     * @return Total number of frames (0-255)
     */
    uint8_t shot_desc_get_frame_count(de1_shot_desc_t *self);

    /**
     * @brief Set the total number of frames in the shot profile
     *
     * @param self Pointer to the shot description structure
     * @param v Total number of frames to set (0-255)
     */
    void shot_desc_set_frame_count(de1_shot_desc_t *self, uint8_t v);

    //==============================================================================
    // Preinfusion Frame Count Access
    //==============================================================================

    /**
     * @brief Get the number of preinfusion frames
     *
     * Preinfusion frames are typically the initial frames of a shot profile
     * that operate at lower pressure to wet the coffee grounds before full
     * extraction begins.
     *
     * @param self Pointer to the shot description structure
     * @return Number of preinfusion frames (0-255)
     */
    uint8_t shot_desc_get_preinfuse_frame_count(de1_shot_desc_t *self);

    /**
     * @brief Set the number of preinfusion frames
     *
     * @param self Pointer to the shot description structure
     * @param v Number of preinfusion frames to set (0-255)
     * @note Should be less than or equal to the total frame count
     */
    void shot_desc_set_preinfuse_frame_count(de1_shot_desc_t *self, uint8_t v);

    //==============================================================================
    // Minimum Pressure Access
    //==============================================================================

    /**
     * @brief Get the minimum pressure limit
     *
     * Retrieves the minimum pressure constraint that applies to all frames
     * in the shot profile, automatically converting from the internal
     * representation (divide by 16) to bar.
     *
     * @param self Pointer to the shot description structure
     * @return Minimum pressure limit in bar
     */
    double shot_desc_get_min_pressure(de1_shot_desc_t *self);

    /**
     * @brief Set the minimum pressure limit
     *
     * Sets the minimum pressure constraint that will apply to all frames
     * in the shot profile, automatically converting to the internal
     * representation (multiply by 16).
     *
     * @param self Pointer to the shot description structure
     * @param v Minimum pressure limit in bar
     * @note This limit will be enforced by the DE1 during shot execution
     */
    void shot_desc_set_min_pressure(de1_shot_desc_t *self, double v);

    //==============================================================================
    // Maximum Flow Rate Access
    //==============================================================================

    /**
     * @brief Get the maximum flow rate limit
     *
     * Retrieves the maximum flow rate constraint that applies to all frames
     * in the shot profile, automatically converting from the internal
     * representation (divide by 16) to ml/s.
     *
     * @param self Pointer to the shot description structure
     * @return Maximum flow rate limit in ml/s
     */
    double shot_desc_get_max_flow(de1_shot_desc_t *self);

    /**
     * @brief Set the maximum flow rate limit
     *
     * Sets the maximum flow rate constraint that will apply to all frames
     * in the shot profile, automatically converting to the internal
     * representation (multiply by 16).
     *
     * @param self Pointer to the shot description structure
     * @param v Maximum flow rate limit in ml/s
     * @note This limit will be enforced by the DE1 during shot execution
     */
    void shot_desc_set_max_flow(de1_shot_desc_t *self, double v);

#ifdef __cplusplus
}
#endif
