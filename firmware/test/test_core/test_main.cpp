#include <unity.h>

#include "pressure.h"
#include "shot_timer.h"
#include "staleness.h"

using namespace bz10;

static const PressureSensorConfig kSensor{0.5f, 4.5f, 12.0f, 0.2f, 4.8f};
static const ShotTimerConfig kTimer{1.5f, 1.0f, 300, 500, 5000};

void setUp() {}
void tearDown() {}

// --- pressure -------------------------------------------------------------

void test_pressure_zero_at_vmin() {
  PressureReading r = sensorVoltsToBar(0.5f, kSensor);
  TEST_ASSERT_FALSE(r.fault);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, r.bar);
}

void test_pressure_full_scale_at_vmax() {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 12.0f, sensorVoltsToBar(4.5f, kSensor).bar);
}

void test_pressure_nine_bar() {
  // 9 bar = 0.5 V + 9/12 * 4 V = 3.5 V
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f, sensorVoltsToBar(3.5f, kSensor).bar);
}

void test_pressure_clamps_small_negative_to_zero() {
  PressureReading r = sensorVoltsToBar(0.4f, kSensor);
  TEST_ASSERT_FALSE(r.fault);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, r.bar);
}

void test_pressure_fault_when_disconnected() {
  TEST_ASSERT_TRUE(sensorVoltsToBar(0.0f, kSensor).fault);
}

void test_pressure_fault_when_shorted_high() {
  TEST_ASSERT_TRUE(sensorVoltsToBar(5.0f, kSensor).fault);
}

// --- shot timer -----------------------------------------------------------

// Feeds a constant pressure from t0 to t1 (exclusive) in 50 ms steps.
// Returns true if any update reported a finished shot.
static bool feed(ShotTimer& t, uint32_t t0, uint32_t t1, float bar) {
  bool done = false;
  for (uint32_t now = t0; now < t1; now += 50) done |= t.update(now, bar);
  return done;
}

void test_shot_detected_with_correct_duration_and_peak() {
  ShotTimer t(kTimer);
  feed(t, 0, 1000, 0.0f);
  feed(t, 1000, 5000, 9.0f);
  feed(t, 5000, 29000, 9.4f);
  TEST_ASSERT_TRUE(t.running());
  bool done = feed(t, 29000, 31000, 0.2f);
  TEST_ASSERT_TRUE(done);
  TEST_ASSERT_FALSE(t.running());
  TEST_ASSERT_EQUAL_UINT32(28000, t.lastShot().durationMs);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 9.4f, t.lastShot().peakBar);
}

void test_short_flush_is_ignored() {
  ShotTimer t(kTimer);
  feed(t, 0, 3000, 9.0f);  // 3 s cooling flush
  TEST_ASSERT_FALSE(feed(t, 3000, 5000, 0.0f));
  TEST_ASSERT_EQUAL_UINT32(0, t.lastShot().durationMs);
}

void test_spike_shorter_than_start_debounce_does_not_start() {
  ShotTimer t(kTimer);
  feed(t, 0, 200, 3.0f);
  t.update(200, 0.0f);
  TEST_ASSERT_FALSE(t.running());
}

void test_brief_dip_does_not_end_shot() {
  ShotTimer t(kTimer);
  feed(t, 0, 10000, 9.0f);
  feed(t, 10000, 10300, 0.5f);  // shorter than stop debounce
  feed(t, 10300, 20000, 9.0f);
  TEST_ASSERT_TRUE(t.running());
  TEST_ASSERT_TRUE(feed(t, 20000, 21000, 0.0f));
  TEST_ASSERT_EQUAL_UINT32(20000, t.lastShot().durationMs);
}

void test_hysteresis_between_stop_and_start_keeps_running() {
  ShotTimer t(kTimer);
  feed(t, 0, 2000, 9.0f);
  feed(t, 2000, 10000, 1.2f);  // below start, above stop: still a shot
  TEST_ASSERT_TRUE(t.running());
}

void test_elapsed_is_zero_when_idle() {
  ShotTimer t(kTimer);
  TEST_ASSERT_EQUAL_UINT32(0, t.elapsedMs(12345));
}

void test_millis_wraparound() {
  ShotTimer t(kTimer);
  uint32_t start = 0xFFFFFFFFu - 10000u;
  for (uint32_t i = 0; i < 400; ++i) t.update(start + i * 50u, 9.0f);  // 20 s, wraps
  bool done = false;
  for (uint32_t i = 400; i < 440; ++i) done |= t.update(start + i * 50u, 0.0f);
  TEST_ASSERT_TRUE(done);
  TEST_ASSERT_EQUAL_UINT32(20000, t.lastShot().durationMs);
}

// --- staleness ------------------------------------------------------------

void test_staleness() {
  Staleness s(2000);
  TEST_ASSERT_TRUE(s.isStale(0));
  s.markValid(1000);
  TEST_ASSERT_FALSE(s.isStale(2500));
  TEST_ASSERT_TRUE(s.isStale(3001));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_pressure_zero_at_vmin);
  RUN_TEST(test_pressure_full_scale_at_vmax);
  RUN_TEST(test_pressure_nine_bar);
  RUN_TEST(test_pressure_clamps_small_negative_to_zero);
  RUN_TEST(test_pressure_fault_when_disconnected);
  RUN_TEST(test_pressure_fault_when_shorted_high);
  RUN_TEST(test_shot_detected_with_correct_duration_and_peak);
  RUN_TEST(test_short_flush_is_ignored);
  RUN_TEST(test_spike_shorter_than_start_debounce_does_not_start);
  RUN_TEST(test_brief_dip_does_not_end_shot);
  RUN_TEST(test_hysteresis_between_stop_and_start_keeps_running);
  RUN_TEST(test_elapsed_is_zero_when_idle);
  RUN_TEST(test_millis_wraparound);
  RUN_TEST(test_staleness);
  return UNITY_END();
}
