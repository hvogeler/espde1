#pragma once
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Decent scale data structure
     * Contains the current state and measurements from the BLE-connected scale
     */
    typedef struct
    {
        double weight;         ///< Current weight reading in grams
        bool is_ble_connected; ///< BLE connection status
    } ds_scale_t;

    enum unit_t
    {
        GRAM,
        OUNCE,
    };

    void scale_tare();
    void scale_led_on_gram();
    void scale_led_on_ounce();
    void scale_led_off();
    void scale_power_off();
    void scale_timer_on();
    void scale_timer_off();
    void scale_timer_reset();
    void set_unit(enum unit_t unit);

    /**
     * @brief Set the BLE connection status for the Decent scale
     * @param v True if BLE is connected, false otherwise
     */
    void scale_set_is_ble_connected(bool v);

    /**
     * @brief Get the current BLE connection status for the Decent scale
     * @return True if BLE is connected, false otherwise
     */
    bool scale_get_is_ble_connected();

    /**
     * @brief Acquire a lock on the scale data structure with timeout
     * @param timeout_ms Timeout in milliseconds to wait for the lock
     * @param loc Location string for debugging purposes
     * @return True if lock was successfully acquired, false on timeout
     */
    bool scale_lock(int timeout_ms, char *loc);

    /**
     * @brief Release the lock on the scale data structure
     */
    void scale_unlock();

    /**
     * @brief Set the current weight reading from the scale
     * @param v Weight value in grams
     */
    void scale_set_weight(double v);

    /**
     * @brief Get the current weight reading from the scale
     * @return Weight value in grams
     */
    double scale_get_weight();

#ifdef __cplusplus
}
#endif
