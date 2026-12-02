#include "Beam.h"
#include <Arduino.h>
#include <esp_timer.h>
#include <soc/gpio_struct.h>

namespace Beam {
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
// The ISR and the main-loop snapshot both hold mux before touching these fields.
static bool initialized, levelHigh, candidate, pending;
static int64_t levelSince;
static uint32_t passages, glitches, lastPassUs;

static inline __attribute__((always_inline)) bool readHigh() {
  return (GPIO.in & (uint32_t(1) << PIN)) != 0;
}

// After restoration, allow a clear dwell before accepting the pulse. Called on
// the next edge as well as in snapshot() so short passages survive TFT redraws.
static inline __attribute__((always_inline)) void settle(int64_t now) {
  if (pending && now - levelSince >= REARM_US) {
    ++passages;
    lastPassUs = uint32_t(levelSince);
    pending = false;
  }
}

static inline __attribute__((always_inline)) void observe(bool high, int64_t now) {
  settle(now);
  if (high == levelHigh)
    return;
  const int64_t elapsed = now - levelSince;
  if (!high) {
    // Two obstructions with too little clear time could be touching pieces or
    // one chattering edge. Reject this cluster and retain evidence in glitches.
    candidate = elapsed >= REARM_US;
    if (!candidate)
      ++glitches;
    pending = false;
  } else {
    if (candidate) {
      if (elapsed >= MIN_BLOCK_US && elapsed < MAX_BLOCK_US)
        pending = true;
      else
        ++glitches;
    }
    candidate = false; // do not count clearing an already-blocked sensor at boot
  }
  levelSince = now;
  levelHigh = high;
}

// EXTERNAL INTERRUPT: capture both edges with the ESP32 hardware timer. There
// are no prints, allocations, delay calls or motor commands in this handler.
static void ARDUINO_ISR_ATTR edgeISR() {
  portENTER_CRITICAL_ISR(&mux);
  observe(readHigh(), esp_timer_get_time());
  portEXIT_CRITICAL_ISR(&mux);
}

void begin() {
  pinMode(PIN, INPUT_PULLUP); // backup pull-up; diagram specifies external 10 kOhm
  portENTER_CRITICAL(&mux);
  levelHigh = readHigh();
  levelSince = esp_timer_get_time();
  passages = glitches = lastPassUs = 0;
  pending = candidate = false;
  initialized = true;
  portEXIT_CRITICAL(&mux);
  attachInterrupt(digitalPinToInterrupt(PIN), edgeISR, CHANGE);
}

Snapshot snapshot() {
  Snapshot s{};
  portENTER_CRITICAL(&mux);
  if (initialized) {
    const int64_t now = esp_timer_get_time();
    observe(readHigh(), now);
    const int64_t elapsed = now - levelSince;
    s.clear = levelHigh;
    s.ready = levelHigh && elapsed >= REARM_US;
    s.stuck = !levelHigh && elapsed >= MAX_BLOCK_US;
    s.passages = passages;
    s.glitches = glitches;
    if (!levelHigh)
      s.blockedUs = elapsed > UINT32_MAX ? UINT32_MAX : uint32_t(elapsed);
    s.lastPassUs = lastPassUs;
  }
  portEXIT_CRITICAL(&mux);
  return s;
}
} // namespace Beam
