#pragma once

// Converts the pressure transducer's output into bar.
//
// Expected sensor: 0..1.2 MPa (0..12 bar) ratiometric transducer, 5 V supply,
// 0.5 V at 0 bar and 4.5 V at full scale. The voltage passed in is the
// voltage at the SENSOR output, i.e. after undoing any divider in front of the
// ADC (see PressureSensorConfig::dividerRatio in config.h).

namespace bz10 {

struct PressureSensorConfig {
  float vMin;         // sensor output at 0 bar (V)
  float vMax;         // sensor output at full scale (V)
  float fullScaleBar; // pressure at vMax (bar)
  float faultLowV;    // below this, the sensor is disconnected or broken
  float faultHighV;   // above this, the signal is shorted to supply
};

struct PressureReading {
  float bar;  // clamped to >= 0
  bool fault; // true if the voltage is outside the plausible window
};

PressureReading sensorVoltsToBar(float sensorVolts, const PressureSensorConfig& cfg);

}  // namespace bz10
