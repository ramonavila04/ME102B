#pragma once
#include <stdint.h>

// Optional, USB-provisioned Pushover reminder. The worker never drives the dispenser.
namespace PickupPhone {
enum class State { Unconfigured, Idle, Queued, Sending, Accepted, Failed, Uncertain };
#if defined(ARDUINO_ARCH_ESP32)
void begin();
void queue(uint8_t detectedPieces, bool scaleAvailable);
void cancel();
State status();
bool handleSetupCommand(const char *line);
#else
// Observability for the host integration suite; no network implementation on the host.
namespace test {
static unsigned queued = 0, cancelled = 0;
static uint8_t pieces = 0;
static bool scaleAvailable = false;
inline void reset() { queued = cancelled = pieces = 0; scaleAvailable = false; }
}
inline void begin() {}
inline void queue(uint8_t count, bool available) {
  ++test::queued;
  test::pieces = count;
  test::scaleAvailable = available;
}
inline void cancel() { ++test::cancelled; }
inline State status() { return State::Unconfigured; }
inline bool handleSetupCommand(const char *) { return false; }
#endif
}
