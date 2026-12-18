#pragma once
#include <math.h>
#include <stdint.h>

// Optional pickup reminder. Beam passages start the clock; scale readings can
// silence the reminder. Neither event commands a motor or clears a pickup alarm.
namespace PickupReminder {
constexpr uint32_t WAIT_MS = 10UL * 60 * 1000;
constexpr uint32_t SETTLE_MS = 2000;
constexpr uint32_t CONFIRM_MS = 2000;
constexpr uint32_t MAX_QUIET_GAP_MS = 5000;
constexpr uint32_t FINAL_WINDOW_AGE_MS = 1500;
constexpr uint16_t MIN_PIECES = 3;
// In units of the saved load-cell calibration. Verify with the actual bowl and
// lightest pickup at the bench. Use two quiet levels and reject downward creep.
constexpr float MIN_DECREASE_G = 0.30f;
constexpr float MAX_WINDOW_SPAN_G = 0.15f;

struct Window {
  float grams, span;
  uint32_t firstAt, lastAt, continuity;
};

enum class Alert { None, Unchanged, ScaleUncertain };

class Watch {
 public:
  void clear() { *this = Watch{}; }
  bool watching() const { return active_; }
  uint32_t lastDropAt() const { return lastDrop_; }

  // Pass the observed beam total for the whole current bowl, across canisters.
  // The caller clears the watch between groups. Replays cannot postpone it.
  void onDrop(uint16_t confirmedGroupTotal, uint32_t passageAt) {
    if (confirmedGroupTotal <= pieces_) return;
    clear();
    pieces_ = confirmedGroupTotal;
    lastDrop_ = passageAt;
    active_ = pieces_ >= MIN_PIECES;
  }

  // Poll even when the HX711 has no valid readings. Each ten-minute window
  // emits at most one alert. The caller handles delivery to the paired phone.
  Alert update(uint32_t now, const Window* sample) {
    if (!active_) return Alert::None;
    if (haveReference_ && now - lastQuietAt_ > MAX_QUIET_GAP_MS) {
      uncertain_ = true;
      haveReference_ = false;
      confirming_ = false;
    }
    if (sample && sample->lastAt - lastDrop_ <= WAIT_MS &&
        int32_t(sample->firstAt - (lastDrop_ + SETTLE_MS)) >= 0 &&
        now - sample->lastAt <= 250U) {
      observe(*sample);
    }
    if (!active_ || now - lastDrop_ < WAIT_MS) return Alert::None;
    active_ = false;
    if (!haveReference_ || uncertain_ || confirming_ || now - lastQuietAt_ > FINAL_WINDOW_AGE_MS ||
        fabsf(latestGrams_ - initialGrams_) >= MIN_DECREASE_G)
      return Alert::ScaleUncertain;
    return Alert::Unchanged;
  }

 private:
  void setReference(const Window& sample) {
    haveReference_ = true;
    confirming_ = false;
    continuity_ = sample.continuity;
    lastQuietAt_ = sample.lastAt;
    initialGrams_ = referenceGrams_ = latestGrams_ = sample.grams;
    referenceSpan_ = sample.span;
  }

  void observe(const Window& sample) {
    if (haveReference_ && sample.continuity != continuity_) {
      // Conversion stream or calibration changed. Old and new levels cannot
      // establish a pickup across the break.
      uncertain_ = true;
      haveReference_ = false;
      confirming_ = false;
    }
    if (!isfinite(sample.grams) || !isfinite(sample.span) ||
        sample.span < 0 || sample.span > MAX_WINDOW_SPAN_G) {
      confirming_ = false;
      return;
    }
    if (!haveReference_) {
      if (sample.lastAt - lastDrop_ > SETTLE_MS + MAX_QUIET_GAP_MS)
        uncertain_ = true;
      setReference(sample);
      return;
    }
    // Each reading averages eight conversions. Re-reading an overlapping
    // window cannot be used as independent evidence that a decrease persisted.
    if (int32_t(sample.firstAt - lastQuietAt_) <= 0) return;
    lastQuietAt_ = sample.lastAt;
    latestGrams_ = sample.grams;

    const float threshold = fmaxf(MIN_DECREASE_G, 2.0f * (referenceSpan_ + sample.span));
    if (referenceGrams_ - sample.grams >= threshold) {
      if (!confirming_) {
        confirming_ = true;
        firstLowAt_ = sample.lastAt;
      } else if (sample.lastAt - firstLowAt_ >= CONFIRM_MS) {
        active_ = false;
      }
      return;
    }
    confirming_ = false;
    // Follow gradual settling downward so it cannot accumulate into a sudden
    // pickup. Ignore positive pressure: releasing a hand back to the previous
    // bowl level must not look like removal.
    if (sample.grams <= referenceGrams_) {
      referenceGrams_ = sample.grams;
      referenceSpan_ = sample.span;
    }
  }

  uint16_t pieces_ = 0;
  uint32_t lastDrop_ = 0, lastQuietAt_ = 0, firstLowAt_ = 0, continuity_ = 0;
  float initialGrams_ = 0, referenceGrams_ = 0, referenceSpan_ = 0, latestGrams_ = 0;
  bool active_ = false, haveReference_ = false, confirming_ = false, uncertain_ = false;
};
}  // namespace PickupReminder
