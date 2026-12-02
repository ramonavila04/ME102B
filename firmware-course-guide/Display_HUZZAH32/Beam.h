#pragma once
#include <stdint.h>

// Adafruit #2167 at the common outlet, original micro-USB HUZZAH32 only.
// Receiver signal uses GPIO21 (Board A, j47) with the Feather's internal pull-up.
namespace Beam {
constexpr uint8_t PIN = 21;
constexpr uint32_t MIN_BLOCK_US = 1000;   // reject sub-millisecond interference
constexpr uint32_t MAX_BLOCK_US = 350000; // a longer obstruction needs inspection
constexpr uint32_t REARM_US = 5000;       // stable clear time separating two passages

// Interface between external interrupt capture and foreground event checkers. Reading a snapshot
// does not clear the counters. Each job subtracts the counters it saw when it started.
struct Snapshot {
  bool clear;           // current optical state: HIGH = clear, LOW = blocked
  bool ready;           // continuously clear for at least REARM_US
  bool stuck;           // currently blocked for at least MAX_BLOCK_US
  uint32_t passages;    // lifetime completed passages; use unsigned differences
  uint32_t glitches;    // lifetime rejected/ambiguous pulse intervals
  uint32_t blockedUs;   // current continuous obstruction duration, zero when clear
  uint32_t lastPassUs;  // micros time of last accepted restoration, wraps like micros()
  // Bench diagnostics only. These fields do not qualify a passage or authorize motion.
  uint32_t rawPulses;   // completed LOW intervals observed from start to finish
  uint32_t shortPulses; // completed LOW intervals below MIN_BLOCK_US
  uint32_t lastPulseUs; // width of the most recent complete LOW interval
};

void begin();
Snapshot snapshot();
} // namespace Beam
