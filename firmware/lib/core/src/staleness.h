#pragma once

#include <stdint.h>

// Tracks when a sensor last delivered a valid value, so the UI can show
// "--" instead of a frozen number when a sensor stops responding.

namespace bz10 {

class Staleness {
 public:
  explicit Staleness(uint32_t maxAgeMs) : maxAgeMs_(maxAgeMs) {}
  void markValid(uint32_t nowMs) { lastValidMs_ = nowMs; seen_ = true; }
  bool isStale(uint32_t nowMs) const { return !seen_ || nowMs - lastValidMs_ > maxAgeMs_; }

 private:
  uint32_t maxAgeMs_;
  uint32_t lastValidMs_ = 0;
  bool seen_ = false;
};

}  // namespace bz10
