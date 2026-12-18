// Outlet optical sensor. The GPIO edge ISR preserves short events between display redraws.
// The foreground obtains a coherent counter snapshot and decides what those events mean for a dose.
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
static bool sawFallingEdge;
static uint32_t rawPulses, shortPulses, lastPulseUs;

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

// Falling starts a candidate interruption. Rising measures its duration. After the clear dwell,
// settle() credits one passage. A pulse that misses the timing criteria cannot confirm a piece.
static inline __attribute__((always_inline)) void observe(bool high, int64_t now) {
  settle(now);
  if (high == levelHigh)
    return;
  const int64_t elapsed = now - levelSince;
  if (!high) {
    sawFallingEdge = true;
    // Two obstructions with too little clear time could be touching pieces or
    // one chattering edge. Reject this cluster and retain evidence in glitches.
    candidate = elapsed >= REARM_US;
    if (!candidate)
      ++glitches;
    pending = false;
  } else {
    // Keep evidence even when the existing dispense filter rejects this pulse.
    // A receiver already LOW at boot has no known starting edge.
    if (sawFallingEdge) {
      ++rawPulses;
      lastPulseUs = elapsed > UINT32_MAX ? UINT32_MAX : uint32_t(elapsed);
      if (lastPulseUs < MIN_BLOCK_US)
        ++shortPulses;
      sawFallingEdge = false;
    }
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
// The GPIO transition invokes this ISR. esp_timer_get_time() provides a timestamp only.
// The timer control interrupt for the wheel is on the other board.
static void ARDUINO_ISR_ATTR edgeISR() {
  portENTER_CRITICAL_ISR(&mux);
  observe(readHigh(), esp_timer_get_time());
  portEXIT_CRITICAL_ISR(&mux);
}

void begin() {
  pinMode(PIN, INPUT_PULLUP);
  portENTER_CRITICAL(&mux);
  levelHigh = readHigh();
  levelSince = esp_timer_get_time();
  passages = glitches = lastPassUs = 0;
  rawPulses = shortPulses = lastPulseUs = 0;
  sawFallingEdge = false;
  pending = candidate = false;
  initialized = true;
  portEXIT_CRITICAL(&mux);
  attachInterrupt(digitalPinToInterrupt(PIN), edgeISR, CHANGE);
}

// Read all fields under the same lock as the ISR. This also settles a completed pulse whose
// clear-dwell deadline passed since the last interrupt.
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
    s.rawPulses = rawPulses;
    s.shortPulses = shortPulses;
    s.lastPulseUs = lastPulseUs;
  }
  portEXIT_CRITICAL(&mux);
  return s;
}
} // namespace Beam
