#pragma once
#include <stdint.h>

// Adafruit #2167 at the common outlet, original micro-USB HUZZAH32 only.
// Receiver signal and a 10 kOhm pull-up to 3V share GPIO21 (Board A, j47).
namespace Beam {
constexpr uint8_t PIN = 21;
constexpr uint32_t MIN_BLOCK_US = 1000;   // reject sub-millisecond interference
constexpr uint32_t MAX_BLOCK_US = 350000; // a longer obstruction needs inspection
constexpr uint32_t REARM_US = 5000;       // stable clear time separating two passages

struct Snapshot {
  bool clear;           // current optical state: HIGH = clear, LOW = blocked
  bool ready;           // continuously clear for at least REARM_US
  bool stuck;           // currently blocked for at least MAX_BLOCK_US
  uint32_t passages;    // lifetime completed passages; use unsigned differences
  uint32_t glitches;    // lifetime rejected/ambiguous pulse intervals
  uint32_t blockedUs;   // current continuous obstruction duration, zero when clear
  uint32_t lastPassUs;  // micros time of last accepted restoration, wraps like micros()
};

void begin();
Snapshot snapshot();
} // namespace Beam
