// ME102B | SHARED UART LINK | Identical copy in each Arduino sketch.
// This file defines the names, limits and packet layout used by both boards.
// Keep the two copies synchronized. Beam decisions are made on the display.
#pragma once
#include <Arduino.h>
#include <stdint.h>
#include <string.h>

// Private wired UART protocol between two little-endian ESP32s. Each endpoint
// receives one packet type. A damaged packet cannot act as a motion command.
namespace Link {
// The angle is implicit in each optical command. A v14 peer would drive C3 at 30°.
constexpr uint8_t VERSION = 15;
constexpr uint8_t CANISTER_COUNT = 3;
constexpr uint8_t CANISTER_MASK = (1U << CANISTER_COUNT) - 1U;
constexpr bool validCanister(uint8_t wheel) { return wheel >= 1 && wheel <= CANISTER_COUNT; }
constexpr uint8_t NUDGE = 4; // Optical step. A job identifies one piece; qty identifies the attempt within that piece.
constexpr uint8_t ROCK = 5;  // One complete empty-wheel jitter pattern on canister 1.
constexpr uint8_t JOG = 6;   // One standalone 15-degree forward bench move on canister 1.
constexpr uint8_t ROCK2 = 7; // Half-size manual jitter with full drive through each cruise segment.
// EDGE is a one-piece commissioning test. The motor waits for a separate scale-approved retry.
constexpr uint8_t EDGE = 8;
// Separate, supervised inert test. It cannot change the bounds on a regular NUDGE job.
constexpr uint8_t DEMO_NUDGE = 9;
constexpr uint8_t MAX_DEMO_ATTEMPTS = 8;
constexpr uint32_t DEMO_PIECE_TIMEOUT_MS = 60000UL;
constexpr bool isOptical(uint8_t command) { return command == NUDGE || command == DEMO_NUDGE; }
constexpr uint8_t EDGE_BACKED_OFF = 1, EDGE_FINISHED = 2; // indexed values when the motor reports DONE
constexpr uint8_t EDGE_BIND_DETECTED = 3; // ADVANCING on the first EDGE pass, from cutoff through backoff
constexpr uint8_t EDGE_FORWARD_DEGREES = 60, EDGE_BACKOFF_DEGREES = 8, EDGE_CREEP_DEG_PER_SEC = 5;
constexpr uint16_t EDGE_QUIET_MS = 250;
constexpr bool isBenchRock(uint8_t command) {
  return command == ROCK || command == ROCK2;
}
constexpr uint8_t NUDGE_DEGREES = 15;        // manual JOG15
constexpr uint8_t STEP_DEGREES = 60;         // manual empty-wheel STEP
// Optical travel per attempt, keyed to the canister selected on the screen.
constexpr uint8_t OPTICAL_STEP_DEGREES[] = {30, 30, 75};
static_assert(sizeof(OPTICAL_STEP_DEGREES) / sizeof(OPTICAL_STEP_DEGREES[0]) == CANISTER_COUNT,
              "Provide a dispense angle for every canister");
constexpr uint8_t dispenseStepDegrees(uint8_t wheel) {
  return validCanister(wheel) ? OPTICAL_STEP_DEGREES[wheel - 1] : 0;
}
// Manual ROCK endpoints in wheel degrees from its starting position. Negative is backward.
constexpr int16_t BENCH_ROCK_TARGETS[] = {-60, -45, -120, -105, -180, -120, -135, -60, -75, 0};
constexpr unsigned BENCH_ROCK_LEGS = sizeof(BENCH_ROCK_TARGETS) / sizeof(BENCH_ROCK_TARGETS[0]);
constexpr double benchRockTargetDegrees(uint8_t command, unsigned index) {
  return command == ROCK2 ? 0.5 * BENCH_ROCK_TARGETS[index] : BENCH_ROCK_TARGETS[index];
}
constexpr unsigned benchRockTravelDegrees(uint8_t command = ROCK) {
  unsigned distance = 0;
  int previous = 0;
  for (int target : BENCH_ROCK_TARGETS) {
    distance += target >= previous ? target - previous : previous - target;
    previous = target;
  }
  return command == ROCK2 ? distance / 2 : distance;
}
static_assert(BENCH_ROCK_TARGETS[BENCH_ROCK_LEGS - 1] == 0 && benchRockTravelDegrees() == 480 &&
              benchRockTravelDegrees(ROCK2) == 240,
              "Check the manual rock travel and its return to the starting position");
// LIMITS. The ordinary NUDGE command uses a 120-degree forward bound, while
// DEMO_NUDGE accepts up to eight canister-specific attempts within the piece timeout.
// The step size determines wheel motion. A beam passage determines the count.
constexpr uint8_t MAX_PATH_DEGREES = 120;
static_assert(EDGE_FORWARD_DEGREES + 2 * EDGE_BACKOFF_DEGREES < MAX_PATH_DEGREES,
              "Allow room for a single back-off and retry within the measured travel budget");
constexpr uint32_t NUDGE_WAIT_MS = 2000;
static_assert(DEMO_PIECE_TIMEOUT_MS > MAX_DEMO_ATTEMPTS * NUDGE_WAIT_MS &&
              DEMO_PIECE_TIMEOUT_MS / NUDGE_WAIT_MS + 1 < UINT8_MAX,
              "Demo attempts must fit the ordinal field before the piece watchdog expires");
constexpr uint8_t maxAttempts(uint8_t wheel) {
  const uint8_t step = dispenseStepDegrees(wheel);
  return step ? MAX_PATH_DEGREES / step : 0;
}
static_assert(maxAttempts(1) == 4 && maxAttempts(2) == 4 && maxAttempts(3) == 1,
              "Check the regular optical travel budget for every canister");
constexpr unsigned forwardTargetDegrees(uint8_t wheel, uint8_t attempt) {
  return attempt >= 1 && attempt <= maxAttempts(wheel) ? unsigned(dispenseStepDegrees(wheel)) * attempt : 0;
}
// CONTROL travels from display to motor. session changes on display restart.
// job identifies the operation. Repeated frames with the same job and attempt
// renew contact, and the motor state machine rejects duplicate motion.
struct Control {
  uint32_t session, job;
  uint8_t command, wheel, qty, reserved; // NUDGE qty = requested attempt, starting at 1
  int32_t reservedEncoderSlots[3];  // Always zero on transmit. Retains the version 14 wire layout.
};
// STATUS travels from motor to display. indexed reports motor-side progress
// (such as the settled attempt number), never a count of pieces in the bowl.
struct Status {
  uint32_t session, job;
  uint8_t phase, indexed, fault, configuredMask;  // NUDGE: last settled attempt; bench STEP: pockets
  int32_t encoder;
};
static_assert(sizeof(Control) == 24 && sizeof(Status) == 16, "Packet layout changed");
inline uint8_t type(const Control&) { return 1; }
inline uint8_t type(const Status&) { return 2; }
// Frame integrity check over version, type, payload length and payload.
inline uint16_t crc(const uint8_t *data, size_t size) {
  uint16_t v = 0xffff;
  while (size--) {
    v ^= uint16_t(*data++) << 8;
    for (int i = 0; i < 8; ++i) v = (v & 0x8000) ? (v << 1) ^ 0x1021 : v << 1;
  }
  return v;
}
template<class IO, class T> void send(IO& io, const T& message) {
  uint8_t frame[sizeof(T)+7] = {0xc5,0x39,VERSION,type(message),sizeof(T)};
  memcpy(frame+5,&message,sizeof(T));
  uint16_t sum = crc(frame+2,3+sizeof(T));
  frame[sizeof(frame)-2] = uint8_t(sum);
  frame[sizeof(frame)-1] = uint8_t(sum>>8);
  io.write(frame,sizeof(frame));
}
// UART event checker. Accumulate bytes across loop passes. A complete matching
// frame with the correct CRC produces one event. Discard bad bytes and resync.
template<class IO, class T> bool receive(IO& io, T& message) {
  static uint8_t frame[sizeof(T)+7];
  static size_t used = 0;
  while (io.available()) {
    int b = io.read();
    if (b < 0) break;
    frame[used++] = uint8_t(b);
    // Retain a possible partial header even when it occurs in a corrupt frame.
    while (used && (frame[0] != 0xc5 || (used>1 && frame[1] != 0x39) ||
           (used>2 && frame[2] != VERSION) || (used>3 && frame[3] != type(message)) ||
           (used>4 && frame[4] != sizeof(T)) ||
           (used==sizeof(frame) && crc(frame+2,3+sizeof(T)) !=
            (frame[sizeof(frame)-2] | (uint16_t(frame[sizeof(frame)-1])<<8))))) {
      --used;
      memmove(frame,frame+1,used);
    }
    if (used == sizeof(frame)) {
      memcpy(&message,frame+5,sizeof(T));
      used = 0;
      return true;
    }
  }
  return false;
}
}
