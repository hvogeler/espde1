# BLE Connection Analysis Report

## Overview
Analysis of BLE initialization and dual connection setup for DE1 espresso machine and Decent Scale communication.

## Initialization Flow ✅

**main.c:68-70** calls the initialization sequence:
1. `de1_ble_init()` - Initializes DE1 machine profile
2. `ds_ble_init()` - Initializes Decent Scale profile
3. `ble_connect()` - Starts common BLE stack and scanning

## Common BLE Stack (ble.c) ✅

- **Bluedroid stack initialization** - Controller, GAP, GATT properly initialized
- **Dual profile registration** - Both `PROFILE_DE1_APP_ID` (0) and `PROFILE_DECENT_SCALE_APP_ID` (1) registered via `esp_ble_gattc_app_register()`
- **Scanning logic** - Handles both device names "DE1" and "Decent Scale" in scan results
- **Connection management** - Uses `gl_profile_tab[]` array to manage both connections simultaneously

## DE1 Machine BLE (de1_ble.c) ✅

- **Profile setup** - `de1_ble_init()` configures `gl_profile_tab[PROFILE_DE1_APP_ID]` with callback `gattc_profile_event_handler_de1`
- **Service discovery** - Looks for service UUID `0xA000`
- **Characteristics** - Maps 10 characteristics including state, shot_info, memory operations
- **Connection state** - Sets `de1_set_is_ble_connected(true)` on successful connection

## Decent Scale BLE (decent_scale_ble.c) ✅

- **Profile setup** - `ds_ble_init()` configures `gl_profile_tab[PROFILE_DECENT_SCALE_APP_ID]` with callback `gattc_profile_event_handler_scale`
- **Service discovery** - Looks for service UUID `0xFFF0`
- **Characteristics** - Maps 2 characteristics (set, notify) for weight data
- **Connection state** - Sets `ds_set_is_ble_connected(true)` on successful connection

## Communication Flow ✅

Both connections can communicate simultaneously:
- **DE1**: Receives shot telemetry via `DE1_CHARAC_SHOT_INFO` notifications
- **Scale**: Receives weight data via `DECENT_SCALE_CHARAC_NOTIFY` notifications
- **Thread safety**: Both use proper mutex locking (`ble_mutex`, `de1_machine_mutex`, `ds_scale_mutex`)

## Conclusion

The implementation correctly supports dual BLE connections with proper service discovery, characteristic mapping, and notification handling for both devices. Both BLE connections are properly initialized and can communicate with their respective devices.

## Key Files Analyzed

- `/main/ble.c` - Common BLE stack and dual connection management
- `/main/de1/de1_ble.c` - DE1 machine-specific BLE implementation
- `/main/decent_scale/decent_scale_ble.c` - Scale-specific BLE implementation
- `/main/main.c:68-70` - Initialization sequence