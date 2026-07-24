#pragma once

#include <stdint.h>

// Keep these values in sync with beacon_receiver/include/app_config.h.
static constexpr char BEACON_DEVICE_NAME[] = "Wallet-Tag";
static constexpr char BEACON_UUID[] = "12345678-1234-1234-1234-123456789abc";
static constexpr uint16_t BEACON_MAJOR = 1;  // Item type: wallet
static constexpr uint16_t BEACON_MINOR = 1;  // Individual tag ID

// RSSI expected at one metre. Calibrate this value for better distance estimates.
static constexpr int8_t BEACON_MEASURED_POWER = -59;

// BLE advertising interval uses 0.625 ms units. 320 units = 200 ms.
static constexpr uint16_t BEACON_AD_INTERVAL_UNITS = 320;
static constexpr uint16_t BEACON_AD_INTERVAL_MS =
    BEACON_AD_INTERVAL_UNITS * 625 / 1000;
