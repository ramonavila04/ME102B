#pragma once
#include <Arduino.h>
#include <time.h>
#include "Transport.h"

// Display-board interface. The state machine asks for time, beam-qualified moves and motor
// status here. Only the motor board drives the TB6612 bridges.
namespace HW {
void begin();
void poll();
bool linkAlive();
bool linkReady();
bool jobFresh();
bool wheelConfigured(uint8_t wheel);
// Optional load-cell measurement and calibration interface. Beam-only jobs can run without a tare.
bool scaleReady();
bool scaleSampling();
enum class TareResult : uint8_t { None, Sampling, Recorded, Unstable, TimedOut, Interrupted };
TareResult tareResult();
const char *tareMessage();
void cancelTare();
void cancelOptionalScaleMeasurement();
bool tareEmpty();
bool stableWeight(float &grams);
bool stableWeightSince(uint32_t since, float &grams);
bool sampleSince(uint32_t since);
bool weightMargin(float &grams);
// Both readings in a pair must share a continuity value. Subtract their grams
// values to cancel the offset of the mounted bowl.
struct WeightWindow {
  float grams, span;
  uint32_t firstAt, lastAt, continuity;
};
bool relativeReady();
bool relativeWindowSince(uint32_t since, WeightWindow &window);
// Read-only bowl checks. The caller must first establish that the bowl is empty.
// These never tare the HX711, count pieces, request motion or authorize a retry.
bool captureBowlBaseline(WeightWindow &empty);
bool bowlGainConfirmed(const WeightWindow &empty, uint32_t settledAt, float &gainGrams);
bool bowlReturnedToBaseline(const WeightWindow &empty, uint32_t since, float confirmedGain);
bool clockNow(struct tm &local);
// Motion request services. beamNudge() rechecks the optical baseline just before sending.
// nudge() and relativeNudge() are alternative scale-based request helpers.
bool beamNudge(uint8_t wheel, uint8_t piece, uint32_t basePassages, uint32_t baseGlitches, uint8_t attempt=1, bool timedDemo=false);
bool nudge(uint8_t wheel, uint8_t piece, uint8_t attempt, float expectedBowlGrams);
bool relativeNudge(uint8_t wheel, uint8_t piece, const WeightWindow &expected,
                   float maxSpan, float maxShift, WeightWindow &before);
bool startBench(bool spin);
bool startBenchJog();
bool startBenchRock();
bool startBenchRock2();
bool startEdgeTest(float &emptyGrams, float &margin);
bool retryEdgeTest(float emptyGrams, uint32_t settledAt);
bool startEdgeDry();
bool retryEdgeDry(uint32_t stoppedAt);
void stop();
extern Link::Status status;
} // namespace HW
