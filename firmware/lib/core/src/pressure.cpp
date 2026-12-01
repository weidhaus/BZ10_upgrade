#include "pressure.h"

namespace bz10 {

PressureReading sensorVoltsToBar(float sensorVolts, const PressureSensorConfig& cfg) {
  PressureReading r{0.0f, false};
  if (sensorVolts < cfg.faultLowV || sensorVolts > cfg.faultHighV) {
    r.fault = true;
    return r;
  }
  float bar = (sensorVolts - cfg.vMin) / (cfg.vMax - cfg.vMin) * cfg.fullScaleBar;
  r.bar = bar < 0.0f ? 0.0f : bar;
  return r;
}

}  // namespace bz10
