#include "shot_timer.h"

namespace bz10 {

ShotTimer::ShotTimer(const ShotTimerConfig& cfg) : cfg_(cfg) {}

uint32_t ShotTimer::elapsedMs(uint32_t nowMs) const {
  return running() ? nowMs - startMs_ : 0;
}

bool ShotTimer::update(uint32_t nowMs, float bar) {
  switch (state_) {
    case State::Idle:
      if (bar >= cfg_.startBar) {
        state_ = State::Starting;
        edgeMs_ = nowMs;
        startMs_ = nowMs;
        peak_ = bar;
      }
      return false;

    case State::Starting:
      if (bar < cfg_.startBar) {
        state_ = State::Idle;
      } else {
        if (bar > peak_) peak_ = bar;
        if (nowMs - edgeMs_ >= cfg_.startDebounceMs) state_ = State::Running;
      }
      return false;

    case State::Running:
      if (bar > peak_) peak_ = bar;
      if (bar < cfg_.stopBar) {
        state_ = State::Stopping;
        edgeMs_ = nowMs;
      }
      return false;

    case State::Stopping:
      if (bar >= cfg_.stopBar) {
        if (bar > peak_) peak_ = bar;
        state_ = State::Running;
        return false;
      }
      if (nowMs - edgeMs_ < cfg_.stopDebounceMs) return false;
      state_ = State::Idle;
      // The shot ended when pressure first dropped, not after the debounce.
      uint32_t duration = edgeMs_ - startMs_;
      if (duration < cfg_.minShotMs) return false;
      last_ = ShotResult{duration, peak_};
      return true;
  }
  return false;
}

}  // namespace bz10
