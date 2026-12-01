#pragma once

// All hardware settings for the add-on monitor live here.
// Pins assume an ESP32 DevKitC V4 plugged into an AZ-Touch MOD board.
// The display pins come from AZ-Delivery's FAQ for the AZ-Touch MOD, not from
// the datasheet: check them against your board before the first power-up.

#include "pressure.h"
#include "shot_timer.h"

namespace cfg {

// --- Display (ILI9341 on the AZ-Touch MOD, hardware SPI: SCK 18, MISO 19, MOSI 23)
constexpr int kTftCs = 5;
constexpr int kTftDc = 4;
constexpr int kTftRst = 22;
constexpr int kTftBacklight = 15;     // LOW = backlight on (per the AZ-Touch FAQ)
constexpr int kTouchCs = 14;          // touch is unused, but its CS must stay HIGH

// --- Thermocouples (MAX31855 boards on the same SPI bus, own chip selects)
constexpr int kBoilerTcCs = 25;
constexpr int kGroupTcCs = 26;

// --- Pressure sensor via ADS1115 on its own I2C pins
constexpr int kI2cSda = 32;
constexpr int kI2cScl = 33;
constexpr uint8_t kAdsAddress = 0x48;
constexpr int kAdsChannel = 0;

// The sensor outputs up to 4.5 V but the ADS1115 runs at 3.3 V, so a divider
// sits in front of it: 10 kOhm from sensor to ADC input, 20 kOhm from ADC
// input to GND. ratio = (10k + 20k) / 20k = 1.5, so 4.5 V becomes 3.0 V.
constexpr float kDividerRatio = 1.5f;

// 0..1.2 MPa sensor, 0.5..4.5 V output. Outside 0.2..4.8 V = wiring fault.
constexpr bz10::PressureSensorConfig kPressureSensor{0.5f, 4.5f, 12.0f, 0.2f, 4.8f};

// --- Shot detection from pump pressure
constexpr bz10::ShotTimerConfig kShotTimer{
    1.5f,   // start above 1.5 bar
    1.0f,   // end below 1.0 bar
    300,    // pressure must stay up 300 ms to count as a start
    500,    // and down 500 ms to count as the end
    5000};  // ignore anything shorter than 5 s (cooling flushes)

// --- Temperatures
// The boiler label says 140 C maximum. Warn well before that.
constexpr float kBoilerWarnC = 130.0f;
constexpr uint32_t kSensorMaxAgeMs = 2000;  // show "--" if a sensor goes quiet

// --- Timing
constexpr uint32_t kPressurePeriodMs = 50;   // 20 samples/s
constexpr uint32_t kTempPeriodMs = 250;
constexpr uint32_t kDisplayPeriodMs = 100;

}  // namespace cfg
