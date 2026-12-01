#pragma once

#include <stdint.h>

// Detects espresso shots from pump pressure alone, so no connection to the
// machine's mains wiring is needed.
//
// A shot starts when pressure stays above startBar for startDebounceMs and
// ends when it stays below stopBar for stopDebounceMs. Events shorter than
// minShotMs (cooling flushes, backflush pulses) are discarded.

namespace bz10 {

struct ShotTimerConfig {
  float startBar;
  float stopBar;
  uint32_t startDebounceMs;
  uint32_t stopDebounceMs;
  uint32_t minShotMs;
};

struct ShotResult {
  uint32_t durationMs;
  float peakBar;
};

class ShotTimer {
 public:
  explicit ShotTimer(const ShotTimerConfig& cfg);

  // Feed one pressure sample. Returns true exactly once when a shot that is
  // long enough has just finished; read it with lastShot().
  bool update(uint32_t nowMs, float bar);

  bool running() const { return state_ == State::Running || state_ == State::Stopping; }
  // Elapsed time of the shot in progress, 0 when idle.
  uint32_t elapsedMs(uint32_t nowMs) const;
  const ShotResult& lastShot() const { return last_; }

 private:
  enum class State { Idle, Starting, Running, Stopping };

  ShotTimerConfig cfg_;
  State state_ = State::Idle;
  uint32_t edgeMs_ = 0;   // when the current debounce window began
  uint32_t startMs_ = 0;  // when pressure first crossed startBar
  float peak_ = 0.0f;
  ShotResult last_{0, 0.0f};
};

}  // namespace bz10
