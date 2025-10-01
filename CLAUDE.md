# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Development Environment Setup

This is an ESP32-S3 project using ESP-IDF v5.4.1. Initialize the development environment:

```bash
# Initialize ESP-IDF environment
. /Users/hvo/esp/v5.4.1/Esp-idf/export.sh
# Alternative path:
. /Users/hvo/esp/esp-idf/export.sh
```

## Common Development Commands

### Building and Flashing
```bash
# Configure the project
idf.py menuconfig

# Build the project
idf.py build

# Flash to device (use appropriate USB port)
idf.py -p /dev/cu.usbmodem101 flash
# Alternative port: /dev/tty.usbmodem101

# Monitor serial output
idf.py -p /dev/cu.usbmodem101 monitor

# Build, flash and monitor in one command
idf.py -p /dev/cu.usbmodem101 flash monitor
```

### Project Configuration
- Target: ESP32-S3
- Flash: 8MB, 80MHz QIO mode  
- SPIRAM: Enabled (Octal mode, 80MHz)
- Display: 800x480 RGB LCD with GT911 touch
- Storage: SD card via SPI

## Architecture Overview

### Core System Modules

1. **DE1 Machine Control** (`main/de1/`)
   - `machine/` - State management, memory registers, water level
   - `shot/` - Real-time brewing telemetry and shot execution
   - `profile/` - Coffee brewing profile management (JSON)
   - `de1_ble.c` - BLE communication with DE1 espresso machine

2. **User Interface** (`main/ui/`)
   - LVGL-based touchscreen interface (800x480)
   - `brew_screen/` - Main brewing interface with multiple panes
   - `components/` - Reusable UI widgets (buttons, charts, fields)
   - `fonts/` - Roboto font resources

3. **BLE Communication** (`main/ble.c`, `main/de1/de1_ble.c`)
   - Dual BLE connections: DE1 machine + Decent scale
   - Real-time telemetry streaming, command execution
   - State monitoring and profile transmission

4. **Storage Management** (`main/sdcard/`, `/profiles/`)
   - SD card-based profile storage (27+ espresso profiles)
   - JSON profile format with cJSON parsing

### Key Data Structures

- `de1_machine_t` - Central machine state container
- `de1_shot_info_t` - Real-time brewing telemetry (BLE packed structure)
- `profile_content_t` - Complete brewing profile definition
- `de1_shot_frame_t` - Individual brewing step parameters

### Threading and Safety
- FreeRTOS with mutex-protected shared resources
- UI Actor pattern for thread-safe UI updates via message queue
- Mutexes: `de1_machine_mutex`, `profiles_mutex`, `ble_mutex`

## Common Development Issues

### Memory Management
- **heap_caps_malloc() stack overflow**: If SPIRAM allocation causes crashes, increase task stack size or use regular malloc() for testing
- Memory leak potential when switching profiles - monitor heap usage

### BLE Connection
- DE1 machine connection via characteristic UUIDs (0xA002, 0xA010, 0xA00D)
- Scale connection independent of machine connection
- Connection state tracked in `de1_machine_t.is_ble_connected`

### Profile System
- Profiles stored as JSON on SD card in `/profiles/` directory
- Dynamic loading/parsing - handle JSON parsing errors gracefully
- Profile activation updates machine state and UI simultaneously

## File Structure Patterns

- Header files contain public interfaces and data structure definitions
- Implementation files typically include corresponding headers plus system dependencies
- UI components follow LVGL patterns with create/update/destroy lifecycle
- BLE characteristics use packed structures for efficient data transmission

## Dependencies

Key external dependencies managed via ESP-IDF component manager:
- `lvgl/lvgl: ^9.3.0` - UI framework
- `espressif/esp_lvgl_port: ^2.6.0` - ESP32 LVGL integration
- `espressif/esp_lcd_touch_gt911: ==1.1.3` - Touch controller driver

## Testing Notes

- Tests function defined in `main.c` - ensure ERROR_CHECK passes
- Memory leak detection available via heap tracing (currently disabled)
- Real-time telemetry requires physical DE1 machine connection for full testing