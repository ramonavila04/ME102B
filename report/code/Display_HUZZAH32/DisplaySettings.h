#pragma once
#include <stdint.h>
#include "Transport.h"

// MICRO-USB HUZZAH32 (screen board). Edit these values, then upload this sketch.
// To change a saved dispensing time, use the knob: View schedule > select entry >
// Edit. Add a dose sets the canister, days, hour, minute and quantity on screen.
// Each scheduled time uses local wall time from the DS3231. No upload is needed.
namespace DisplaySettings {
// The class demonstrator uses inert pieces. The beam counts every piece; the
// optional scale diagnostics never authorize or prevent a dispense in this mode.
#ifndef ME102B_INERT_USE_SCALE
#define ME102B_INERT_USE_SCALE 0
#endif
constexpr bool USE_SCALE_IN_INERT_TESTS = ME102B_INERT_USE_SCALE != 0;
#ifndef ME102B_BEAM_DEMO_DEFAULT
#define ME102B_BEAM_DEMO_DEFAULT (!ME102B_INERT_USE_SCALE)
#endif
constexpr bool BEAM_DEMO_DEFAULT = ME102B_BEAM_DEMO_DEFAULT != 0;
static_assert(!BEAM_DEMO_DEFAULT || !USE_SCALE_IN_INERT_TESTS,
              "Select either the beam-only demonstrator or the scale-checked configuration");
// Settings shared by the menu and scheduler on this board. The control boards must also agree
// on motion angle, optical wait and retry limit. Those protocol settings live in Transport.h.
constexpr uint8_t MAX_PIECES_PER_DOSE = 6;    // Per selected canister.
constexpr unsigned MINUTE_STEP = 1;           // 1 = any minute; 5 or 15 = coarser picker
// dispenseStepDegrees(wheel) and NUDGE_WAIT_MS are shared with the motor in Transport.h.
constexpr uint32_t WEIGHT_TIMEOUT_MS = 5000;  // maximum wait for bowl corroboration after the last optical window
// A multi-item delivery needs a stable positive increase relative to its empty-bowl baseline.
constexpr float DELTA_MIN_GAIN_G = 0.10f;       // bench floor; the required gain also includes a drift allowance
constexpr float DELTA_MAX_SPAN_G = 0.15f;       // maximum peak-to-peak variation within either average
constexpr float TARE_MAX_SPAN_G = 0.15f;        // reject moving zero when the grams/count factor is known
constexpr float DELTA_DRIFT_G_PER_SEC = 0.006f; // provisional allowance; check with an empty wheel at test speed
static_assert(DELTA_MIN_GAIN_G > 0 && DELTA_MAX_SPAN_G > 0 && DELTA_DRIFT_G_PER_SEC >= 0,
              "Check the relative load-cell settings.");
// Application deadlines: the foreground compares a timestamp with each interval without
// holding the menu loop in a long delay. BEAM_LIVE_UPDATE_MS sets the report rate only.
constexpr uint32_t REMINDER_MS = 5 * 60000UL; // repeat the on-screen check/pickup reminder
constexpr uint32_t BATCH_START_WINDOW_MS = 2 * 60000UL; // latest next start in a same-minute group
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;
constexpr uint32_t BEAM_LIVE_UPDATE_MS = 100; // serial and Calibration readout, even when the beam stays clear
constexpr uint32_t SELECT_HOLD_MS = 1000;     // long Select acts as Back
constexpr uint32_t ACK_TIMEOUT_MS = 500;      // allow peer to acknowledge a new job
constexpr uint32_t NEXT_IDLE_TIMEOUT_MS = 5000; // allow peer to acknowledge a stop
constexpr uint32_t BENCH_POCKET_TIMEOUT_MS = 12000; // allows a slow 60-degree STEP plus settling
constexpr uint32_t BENCH_JOG_TIMEOUT_MS = 5000;     // one empty-wheel JOG15
constexpr uint32_t BENCH_EDGE_TIMEOUT_MS = 25000;   // 60-degree creep plus back-off and settling
constexpr uint32_t BENCH_ROCK_TIMEOUT_MS = 15000;   // the whole multi-stroke empty-wheel rock

struct PieceMass {
    float grams;          // measured mean for ONE item from this canister
    float variationGrams; // allowed deviation per item, based on samples
};
// Legacy scale test configuration only. The beam counts crossings. Scale gain alone never establishes a quantity.
constexpr PieceMass EXPECTED_PIECE[Link::CANISTER_COUNT] = {
    {0, 0},  // canister 1
    {0, 0},  // canister 2
    {0, 0},  // canister 3
};

static_assert(MINUTE_STEP > 0 && MINUTE_STEP <= 60 && 60 % MINUTE_STEP == 0,
              "MINUTE_STEP must divide 60 evenly.");
static_assert(WEIGHT_TIMEOUT_MS > Link::NUDGE_WAIT_MS + 1000,
              "Allow extra time for a moving bowl to settle.");
static_assert(REMINDER_MS > 0 && REMINDER_MS <= 0x7fffffffUL, "Invalid reminder interval.");
}
