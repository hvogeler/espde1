#pragma once
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @file de1_numbers.h
     * @brief DE1 espresso machine number encoding/decoding utilities
     *
     * This module provides functions to convert between standard floating-point
     * numbers and the DE1's proprietary 8-bit floating-point format (F8.1.7).
     * The F8.1.7 format uses 1 bit for range selection and 7 bits for value,
     * providing different precision ranges for optimal representation of
     * espresso brewing parameters.
     */

    //==============================================================================
    // DE1 F8.1.7 Format Conversion Functions
    //==============================================================================

    /**
     * @brief Decode DE1's F8.1.7 format to standard double
     *
     * Converts a single byte from DE1's proprietary F8.1.7 floating-point format
     * to a standard double-precision floating-point number. The F8.1.7 format
     * uses the high bit to determine the interpretation:
     * - High bit = 0: Value represents 0.0 to 12.7 with 0.1 precision (value / 10.0)
     * - High bit = 1: Value represents 1.0 to 127.0 with 1.0 precision (value & 0x7F)
     *
     * @param v The 8-bit value in F8.1.7 format to decode
     * @return The decoded floating-point value
     *
     * @note Range 1 (bit 7 = 0): 0.0 to 12.7 in steps of 0.1
     * @note Range 2 (bit 7 = 1): 1.0 to 127.0 in steps of 1.0
     *
     * @par Examples:
     * @code
     * uint8_t val1 = 0x32;  // Binary: 00110010
     * double result1 = decode817(val1);  // = 5.0 (50 / 10.0)
     *
     * uint8_t val2 = 0x95;  // Binary: 10010101
     * double result2 = decode817(val2);  // = 21.0 (0x15 = 21)
     * @endcode
     */
    double decode817(uint8_t v);

    /**
     * @brief Encode standard double to DE1's F8.1.7 format
     *
     * Converts a standard double-precision floating-point number to DE1's
     * proprietary F8.1.7 format. The function automatically selects the
     * appropriate range and precision based on the input value:
     * - Values 0.0 to 12.75: Encoded with 0.1 precision (multiply by 10, high bit = 0)
     * - Values 12.76 to 127.0: Encoded with 1.0 precision (round to integer, high bit = 1)
     *
     * @param v_double The double-precision value to encode
     * @param v_817 Pointer to store the resulting 8-bit F8.1.7 encoded value
     * @return ESP_OK on success, ESP_ERR_INVALID_ARG if value is out of range
     *
     * @retval ESP_OK Successfully encoded the value
     * @retval ESP_ERR_INVALID_ARG Input value >= 127.5 (out of representable range)
     *
     * @pre v_817 must point to valid memory for a uint8_t
     * @pre v_double must be in range [0.0, 127.5)
     *
     * @par Value Ranges:
     * - Range 1: [0.0, 12.75] → Encoded as (value * 10) with high bit = 0
     * - Range 2: (12.75, 127.0] → Encoded as rounded integer with high bit = 1
     * - Invalid: >= 127.5 → Returns ESP_ERR_INVALID_ARG
     *
     * @par Examples:
     * @code
     * uint8_t encoded;
     *
     * // Example 1: Low precision range
     * esp_err_t err1 = encode817(3.7, &encoded);
     * // Result: encoded = 0x25 (37 decimal, high bit = 0)
     *
     * // Example 2: High precision range
     * esp_err_t err2 = encode817(25.3, &encoded);
     * // Result: encoded = 0x99 (25 | 0x80, high bit = 1)
     *
     * // Example 3: Out of range
     * esp_err_t err3 = encode817(200.0, &encoded);
     * // Result: err3 = ESP_ERR_INVALID_ARG
     * @endcode
     *
     * @warning Values exactly at the boundary (12.75) may have rounding behavior
     *          that depends on the floating-point representation
     */
    esp_err_t encode817(double v_double, uint8_t *v_817);

#ifdef __cplusplus
}
#endif
