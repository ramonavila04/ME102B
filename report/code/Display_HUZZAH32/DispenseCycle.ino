// Common chute optical counter. The beam-only prototype can credit two distinct
// passages during one move. A clean miss can authorize another move only in a
// supervised inert-piece run. Ambiguous signals stop all runs.
// A crossing cannot distinguish touching pieces. Supervise prototype runs.
// Display state machine for a single canister, then optional handoff. The project uses event checkers
// to classify inputs and service functions to request motion, enter a state, or update the screen.
static uint32_t beamJobPasses = 0, beamJobGlitches = 0, opticalDoneUs = 0;
// The UART expects consecutive motor jobs. A job can yield two physical pieces.
static uint8_t motionItem = 0;
static bool opticalSelectHeld = false;
// Starts with the first move for this item. The wait for the bowl and the
// pickup screen never consume its time, and another move never renews it.
static uint32_t demoPieceStartedMs = 0;
constexpr uint32_t BOWL_CONFIRM_TIMEOUT_MS = 120000UL;

// A one-use visual empty-bowl confirmation. Never save across a restart.
static bool scheduledBowlArmed = false;
static Beam::Snapshot armReading{};
static HW::WeightWindow emptyWindow{};
static float confirmedBowlGain = 0;
static bool gotEmptyWindow = false;
static bool allowInertRetries = false, haveItemBaseline = false;
static bool beamOnlyJob = false; // Latched at job start; the operator must see and empty the bowl.
static HW::WeightWindow itemBaseline{};
constexpr uint32_t RETRY_GUARD_US = 150000UL;

// Elapsed-time checker. This deadline is measured from the first move of this item.
bool demoPieceTimedOut() {
  return allowInertRetries && uint32_t(millis() - demoPieceStartedMs) >= Link::DEMO_PIECE_TIMEOUT_MS;
}

void invalidateScheduledBowl() { scheduledBowlArmed = false; }
bool scheduledBowlMatches(const Beam::Snapshot &s) {
  return scheduledBowlArmed && s.ready && !s.stuck &&
         s.rawPulses == armReading.rawPulses && s.glitches == armReading.glitches &&
         s.passages == armReading.passages;
}
// A verified, tared scale can independently establish an empty bowl.
// An unavailable zero is distinct from a known occupied or unstable bowl.
enum class EmptyReading { Unknown, Empty, Hold };
EmptyReading checkBowlZero();
EmptyReading checkBowlZero() {
  float margin, grams;
  if (!HW::weightMargin(margin)) return EmptyReading::Unknown;
  return HW::stableWeight(grams) && fabsf(grams) <= margin ? EmptyReading::Empty : EmptyReading::Hold;
}
bool armScheduledBowl() {
  invalidateScheduledBowl();
  const auto s = Beam::snapshot();
  if (pendingInspection || activeJob || backHeld() || !beamTestAllowsDispense() || !s.ready || s.stuck)
    return false;
  if (inertDemoRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS) {
    // Visual confirmation is explicit. A STOP for the preceding group member
    // may still be awaiting its idle reply; the queue checks idle before motion.
    if (!HW::linkAlive() || HW::status.fault) return false;
  } else if (checkBowlZero() == EmptyReading::Hold) return false;
  armReading = s;
  scheduledBowlArmed = true;
  return true;
}
// SERVICE. Any intervening beam activity, Back, or lost/faulted motor link
// revokes the one-use demo arm, even if the sensor clears or the link returns.
void serviceDemoArm(bool stopping) {
  if (!scheduledBowlArmed || !inertDemoRetries || DisplaySettings::USE_SCALE_IN_INERT_TESTS) return;
  if (stopping || !HW::linkAlive() || HW::status.fault || !scheduledBowlMatches(Beam::snapshot()))
    invalidateScheduledBowl();
}

void beginOpticalMove();

// A SELECT held before a new prompt cannot confirm that prompt on release.
void armOpticalPrompt() {
  opticalSelectHeld = selBtn.stable == LOW || selBtn.lastRead == LOW || digitalRead(PIN_SELECT) == LOW;
}
bool freshOpticalSelect(BtnEvent e) {
  if (!opticalSelectHeld)
    return e == BTN_SHORT;
  if (selBtn.stable == HIGH && selBtn.lastRead == HIGH && digitalRead(PIN_SELECT) == HIGH)
    opticalSelectHeld = false;
  return false;
}

// Retained for independent scale calibration/commissioning.
bool massFitsBatch(PieceMass profile, unsigned quantity, float grams, float noiseMargin) {
  return profile.grams == 0 ||
         fabsf(grams - quantity * profile.grams) <= quantity * profile.variationGrams + noiseMargin;
}

const char *motionFaultName(uint8_t fault) {
  switch (fault) {
    case 1: return "JAM";
    case 2: return "WHEEL NOT SET UP";
    case 4: return "LINK LOST";
    case 5: return "EXCESS WHEEL TRAVEL";
    case 6: return "STOPPED / INSPECT";
    case 7: return "ENCODER FAULT";
    case 8: return "MOTION TIMEOUT";
    default: return "CONTROLLER FAULT";
  }
}

// EVENT CHECKER. Compare monotonic counters, preserving events even while the
// display draws. Unsigned subtraction also covers counter rollover.
const char *beamFault(const Beam::Snapshot &s, bool betweenMoves) {
  if (s.stuck) return "BEAM BLOCKED";
  if (s.glitches != beamJobGlitches) return "AMBIGUOUS BEAM PULSE";
  const uint32_t newPasses = s.passages - (beamJobPasses + detectedDrops);
  if (betweenMoves && (newPasses != 0 || !s.ready)) return "LATE OR EXTRA DROP";
  if (newPasses > (DisplaySettings::BEAM_DEMO_DEFAULT ? 2U : 1U)) return "EXTRA BEAM CROSSING";
  return nullptr;
}

// EVENT CHECKER. A scheduled job and a manual job use the same requirements.
const char *checkOpticalSetup(uint8_t wheel, uint8_t qty, const Beam::Snapshot &s, bool sameGroup) {
  if (!Link::validCanister(wheel) || qty < 1 || qty > MAX_PIECES_PER_DOSE) return "INVALID DOSE";
  // Only an in-progress handoff may own the prior canister's inspection marker.
  if (pendingInspection != sameGroup) return "INSPECT BOWL";
  if (!storageReady) return "STORAGE ERROR";
  if (!HW::linkReady() || !HW::linkAlive()) return "LINK NOT READY";
  if (!HW::wheelConfigured(wheel)) return "WHEEL NOT SET UP";
  if (!beamTestAllowsDispense()) return "TEST BEAM IN SETUP";
  if (!s.ready || s.stuck) return "CHECK BEAM PATH";
  return nullptr;
}

// SERVICE. Only the final manual Start button carries manualSelected=true.
// A Calibration request still waits for its physical start button. Every route
// records the inspection marker before sending any command to the motor.
void startDispenseRoute(uint8_t wheel, uint8_t qty, bool manualSelected) {
  const Beam::Snapshot s = Beam::snapshot();
  // While the next scheduled canister waits for idle acknowledgement, the chute
  // still belongs to the completed canister. Never absorb a late pellet into a
  // fresh baseline, even if it has cleared the beam by the time we poll.
  if (batchCount && batchNext > 1) {
    if (const char *err = beamFault(s, true)) { enterAlarm(err); return; }
  }
  const bool armedForThisJob = scheduledBowlMatches(s);
  const bool sameGroup = DisplaySettings::BEAM_DEMO_DEFAULT && state == ST_GROUP_HANDOFF &&
                         activeJob && batchNext > 1 && batchNext <= batchCount;
  invalidateScheduledBowl();
  gotEmptyWindow = false;
  confirmedBowlGain = 0;
  detectedDrops = 0;
  nudgeAttempt = 0;
  motionItem = 0;
  countConfirmed = false;
  activeJob = false;
  allowInertRetries = DisplaySettings::BEAM_DEMO_DEFAULT || (inCalibration && calibrationDose) || inertDemoRetries;
  beamOnlyJob = allowInertRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS;
  haveItemBaseline = false;
  if (const char *err = checkOpticalSetup(wheel, qty, s, sameGroup)) {
    enterAlarm(err);
    return;
  }
  if (!sameGroup && prefs.putBool("pending", true) != 1) {
    storageReady = false;
    enterAlarm("STORAGE ERROR");
    return;
  }
  pendingInspection = true;
  activeWheel = wheel;
  requestedQty = qty;
  beamJobPasses = s.passages;
  beamJobGlitches = s.glitches;
  if (!sameGroup) clearPickupWatch();
  pickupPassagesSeen = s.passages;
  // In the course prototype the RTC or the manual Start button initiates the
  // job. The system cannot sense whether the bowl is fitted in this mode.
  if (DisplaySettings::BEAM_DEMO_DEFAULT && !inCalibration && (batchCount || manualSelected)) {
    beginOpticalMove();
    return;
  }
  // Optional legacy configuration retains its scale or visual preflight.
  if (batchCount && !inCalibration) {
    if (beamOnlyJob) {
      if (armedForThisJob) beginOpticalMove();
      else enterAlarm("BOWL NOT ARMED"); // The minute was consumed; never replay it later.
      return;
    }
    const EmptyReading empty = checkBowlZero();
    if (empty == EmptyReading::Empty || (empty == EmptyReading::Unknown && armedForThisJob)) {
      beginOpticalMove();
      return;
    }
  }
  state = ST_BOWL_READY;
  stateStartMs = millis();
  armOpticalPrompt();
  tft.fillScreen(COL_BG);
  drawTitle("Check the bowl");
  char label[40];
  snprintf(label, sizeof(label), "C%u: requested %u", wheel, qty);
  centerText(label, 65, 2, COL_TEXT);
  centerText("Install and empty bowl", 105, 2, COL_TEXT);
  centerText("Clear the chute. Hands off.", 145, 1, COL_HINT);
  if (beamOnlyJob)
    centerText("Beam only: visually check empty bowl", 176, 1, COL_WARN);
  else if (allowInertRetries) {
    snprintf(label, sizeof(label), "Inert test: up to %u moves per item", unsigned(Link::MAX_DEMO_ATTEMPTS));
    centerText(label, 176, 1, COL_WARN);
  }
  drawHint("SELECT: bowl empty, start   BACK: cancel");
  Serial.printf("C%u x%u waiting for empty-bowl confirmation. Wheel has not moved.\n", wheel, qty);
}
void startDispense(uint8_t wheel, uint8_t qty) { startDispenseRoute(wheel, qty, false); }

// SERVICE. One index at a time. An ordinal identifies the move within this piece.
// Hardware verifies the beam counters again immediately before issuing motion.
// DISPENSING entry: send one bounded request and record its attempt number. The wire job number
// counts motor jobs. Two beam crossings from one job still count as two pieces for this canister.
void beginOpticalMove() {
  if (backHeld()) {
    enterAlarm("STOPPED / INSPECT");
    return;
  }
  const uint8_t piece = detectedDrops + 1;
  const uint8_t nextMotionItem = nudgeAttempt ? motionItem : uint8_t(motionItem + 1);
  if (allowInertRetries && nudgeAttempt && demoPieceTimedOut()) {
    enterAlarm("NO DROP / TIMED OUT"); return;
  }
  // The ordinal is shared with the motor controller. Each item starts at one.
  // The eighth clean miss is handled after its entire observation window.
  const uint8_t attempt = nudgeAttempt + 1;
  if (!attempt || attempt > (allowInertRetries ? Link::MAX_DEMO_ATTEMPTS : 1)) {
    enterAlarm("NO DROP / CHECK PATH"); return;
  }
  if (!beamOnlyJob && piece == 1 && attempt == 1 && checkBowlZero() == EmptyReading::Hold) {
    enterAlarm("CHECK EMPTY BOWL"); return;
  }
  if (!beamOnlyJob && attempt == 1) {
    haveItemBaseline = HW::captureBowlBaseline(itemBaseline);
    if (requestedQty > 1) {
      if (!haveItemBaseline ||
          (piece > 1 && (!gotEmptyWindow || itemBaseline.continuity != emptyWindow.continuity))) {
        enterAlarm("SCALE NOT READY"); return;
      }
      if (piece == 1) { emptyWindow = itemBaseline; gotEmptyWindow = true; }
    }
  }
  if (allowInertRetries && attempt == 1) demoPieceStartedMs = millis();
  if (!beamTestAllowsDispense() || !HW::beamNudge(activeWheel, nextMotionItem, beamJobPasses + detectedDrops, beamJobGlitches,
                                     attempt, allowInertRetries)) {
    enterAlarm("BEAM / MOVE REJECTED");
    return;
  }
  activeJob = true;
  motionItem = nextMotionItem;
  state = ST_DISPENSING;
  nudgeAttempt = attempt;
  jobStartedMs = millis();
  tft.fillScreen(COL_BG);
  drawTitle("Dispensing");
  char label[40];
  snprintf(label, sizeof(label), "C%u   Item %u of %u", activeWheel, piece, requestedQty);
  centerText(label, 70, 2, COL_TEXT);
  const unsigned degrees = Link::dispenseStepDegrees(activeWheel);
  snprintf(label, sizeof(label), "%u deg / try %u of %u", degrees, attempt,
           allowInertRetries ? unsigned(Link::MAX_DEMO_ATTEMPTS) : 1U);
  centerText(label, 120, 2, COL_TEXT);
  drawHint("Hands off. BACK: stop and inspect");
  Serial.printf("C%u item %u/%u, try %u: %u-degree move. Watching outlet beam.\n",
                activeWheel, piece, requestedQty, attempt, degrees);
}

void bowlReadyLoop(BtnEvent button) {
  if (button == BTN_LONG || backHeld()) { enterAlarm("START CANCELLED"); return; }
  if (millis() - stateStartMs >= BOWL_CONFIRM_TIMEOUT_MS ||
      (batchCount && millis() - batchStartedMs >= BATCH_START_WINDOW_MS)) {
    enterAlarm("BOWL CHECK EXPIRED");
    return;
  }
  if (!HW::linkReady() || !HW::linkAlive()) { enterAlarm("LINK NOT READY"); return; }
  if (const char *err = beamFault(Beam::snapshot(), true)) { enterAlarm(err); return; }
  if (freshOpticalSelect(button)) beginOpticalMove();
}

struct OpticalJobEvent {
  enum Kind { Wait, Settled, Fault, ExtraPiece } kind;
  const char *reason;
};
OpticalJobEvent checkOpticalJob(BtnEvent e, const Beam::Snapshot &s);
bool serviceOpticalJob(OpticalJobEvent ev);

// Independent pickup monitoring also covers clean crossings that trigger an
// over-count alarm. Ignore passages outside the active move/settling window,
// including hand tests in Calibration and activity while the bowl awaits pickup.
void observePickupPassages(const Beam::Snapshot &s) {
  if (!activeJob || s.glitches != beamJobGlitches || s.passages == pickupPassagesSeen)
    return;
  if (state == ST_CHECKING && int32_t(s.lastPassUs - (opticalDoneUs + Link::NUDGE_WAIT_MS * 1000U)) > 0)
    return;
  const uint32_t newPasses = s.passages - pickupPassagesSeen;
  pickupPassagesSeen = s.passages;
  const uint16_t capacity = UINT16_MAX - pickupPieces;
  pickupPieces += newPasses <= capacity ? uint16_t(newPasses) : capacity;
  const uint32_t ageUs = micros() - s.lastPassUs;
  pickupWatch.onDrop(pickupPieces, millis() - ageUs / 1000U);
}

// EVENT CHECKER. Back and faults take priority over DONE or SELECT.
OpticalJobEvent checkOpticalJob(BtnEvent e, const Beam::Snapshot &s) {
  if (e == BTN_LONG || backHeld()) return {OpticalJobEvent::Fault, "STOPPED / INSPECT"};
  if (!activeJob) return {OpticalJobEvent::Fault, "JOB LOST"};
  if (!HW::linkAlive()) return {OpticalJobEvent::Fault, "LINK LOST"};
  if (const char *err = beamFault(s, state == ST_WEIGHING || state == ST_WAITING))
    return {OpticalJobEvent::Fault, err};
  if ((state == ST_DISPENSING || state == ST_CHECKING) && demoPieceTimedOut())
    return {OpticalJobEvent::Fault, "NO DROP / TIMED OUT"};
  const uint32_t elapsed = millis() - jobStartedMs;
  if (state == ST_DISPENSING && elapsed >= BENCH_POCKET_TIMEOUT_MS)
    return {OpticalJobEvent::Fault, "MOTION TIMEOUT"};
  if (!HW::jobFresh())
    return elapsed >= ACK_TIMEOUT_MS ? OpticalJobEvent{OpticalJobEvent::Fault, "NO MOTOR ACK"}
                                    : OpticalJobEvent{OpticalJobEvent::Wait, nullptr};
  if (HW::status.fault || HW::status.phase == 4)
    return {OpticalJobEvent::Fault, motionFaultName(HW::status.fault)};
  const bool settled = HW::status.phase == 3 && HW::status.indexed == nudgeAttempt;
  const bool moving = state == ST_DISPENSING && HW::status.phase == 1 && HW::status.indexed + 1 == nudgeAttempt;
  if (settled || moving) {
    const uint32_t uncredited = s.passages - (beamJobPasses + detectedDrops);
    const bool inWindow = state == ST_DISPENSING ||
        (state == ST_CHECKING && int32_t(s.lastPassUs - (opticalDoneUs + Link::NUDGE_WAIT_MS * 1000U)) <= 0);
    if (DisplaySettings::BEAM_DEMO_DEFAULT && s.ready && inWindow && uncredited == 2 &&
        detectedDrops + 2 > requestedQty)
      return {OpticalJobEvent::ExtraPiece, nullptr};
    return {settled ? OpticalJobEvent::Settled : OpticalJobEvent::Wait, nullptr};
  }
  return {OpticalJobEvent::Fault, "UNEXPECTED MOTION"};
}
// Counting service. Credit distinct qualified crossings from this canister. Never infer a piece
// from the encoder angle, motor job number, or an increase in bowl weight.
void creditPassages(uint8_t count) {
  detectedDrops += count;
  if (DisplaySettings::BEAM_DEMO_DEFAULT && batchCount) groupConfirmedPieces += count;
  Serial.printf("Beam credited %u. C%u: %u detected / %u requested.\n",
                count, activeWheel, detectedDrops, requestedQty);
}
bool serviceOpticalJob(OpticalJobEvent ev) {
  if (ev.kind == OpticalJobEvent::Fault) enterAlarm(ev.reason);
  if (ev.kind == OpticalJobEvent::ExtraPiece) {
    creditPassages(2);
    enterAlarm("EXTRA PIECE");
  }
  return ev.kind == OpticalJobEvent::Settled;
}

// DISPENSING to CHECKING: only a matching settled motor reply starts the observation window.
// Optical passages are already being captured while the wheel is moving.
void dispensingLoop(BtnEvent e) {
  const Beam::Snapshot s = Beam::snapshot();
  observePickupPassages(s);
  if (!serviceOpticalJob(checkOpticalJob(e, s))) return;
  opticalDoneUs = micros();
  state = ST_CHECKING;
  stateStartMs = millis();
  tft.fillRect(0, 104, 320, 46, COL_BG);
  centerText("Watching for late drops", 120, 2, COL_TEXT);
  Serial.printf("Wheel settled. Observing the common chute for %lu ms.\n",
                (unsigned long)Link::NUDGE_WAIT_MS);
}

// SERVICE. Enter pickup once, without a per-piece confirmation button.
void showDoseReady() {
  state = ST_WAITING;
  stateStartMs = millis();
  reminderAt = stateStartMs + REMINDER_MS;
  armOpticalPrompt();
  tft.fillScreen(COL_BG);
  drawTitle("Ready for pickup");
  char label[46];
  if (DisplaySettings::BEAM_DEMO_DEFAULT && batchCount > 1)
    snprintf(label, sizeof(label), "Group: %u of %u crossings", groupConfirmedPieces, groupRequestedPieces);
  else snprintf(label, sizeof(label), "C%u: %u of %u crossings", activeWheel, detectedDrops, requestedQty);
  centerText(label, 70, 2, COL_TEXT);
  if (beamOnlyJob) {
    centerText("Beam only - visually count pieces", 107, 1, COL_WARN);
  } else if (requestedQty > 1) {
    snprintf(label, sizeof(label), "Bowl gained %.2f g", confirmedBowlGain);
    centerText(label, 107, 2, COL_TEXT);
  }
  centerText("Check count, then empty bowl", 147, 1, COL_HINT);
  drawHint("SELECT: bowl emptied    BACK: inspect");
  if (DisplaySettings::BEAM_DEMO_DEFAULT && batchCount > 1)
    Serial.printf("Ready for pickup. Group: %u of %u crossings. Check the visible count.\n", groupConfirmedPieces, groupRequestedPieces);
  else Serial.printf("Ready for pickup. C%u: %u crossings. Check the visible count.\n", activeWheel, detectedDrops);
}

// SERVICE. Keep the completed member's beam counters and durable inspection
// marker intact until the peer acknowledges STOP. No pickup occurs here.
void beginGroupHandoff() {
  HW::stop();
  state = ST_GROUP_HANDOFF;
  batchWaitMs = millis();
  tft.fillScreen(COL_BG);
  drawTitle("Dispensing group");
  char text[40];
  snprintf(text, sizeof(text), "%u of %u pieces counted", groupConfirmedPieces, groupRequestedPieces);
  centerText(text, 90, 2, COL_TEXT);
  drawHint("Switching canisters. Hands clear. BACK: stop");
}
void groupHandoffLoop(bool stopRequested) {
  if (stopRequested || backHeld()) { enterAlarm("GROUP CANCELLED"); return; }
  if (!DisplaySettings::BEAM_DEMO_DEFAULT || !activeJob || !pendingInspection ||
      !batchNext || batchNext >= batchCount) { enterAlarm("GROUP LOST"); return; }
  if (!HW::linkAlive()) { enterAlarm("LINK LOST"); return; }
  if (HW::status.fault) { enterAlarm(motionFaultName(HW::status.fault)); return; }
  if (const char *err = beamFault(Beam::snapshot(), true)) { enterAlarm(err); return; }
  if (millis() - batchWaitMs >= DisplaySettings::NEXT_IDLE_TIMEOUT_MS) { enterAlarm("STOP NOT CONFIRMED"); return; }
  if (!HW::linkReady()) return;
  const Dose next = batch[batchNext++];
  startDispense(next.wheel, next.qty);
}

// EVENT CHECKER. A restoration at the deadline is allowed to finish its clear dwell.
enum class DropResult { Pending, One, Two, None, NotClear, Late };
DropResult checkSettledDrop(const Beam::Snapshot &s);
DropResult checkSettledDrop(const Beam::Snapshot &s) {
  const uint32_t dwellUs = Link::NUDGE_WAIT_MS * 1000UL;
  if (uint32_t(micros() - opticalDoneUs) < dwellUs + Beam::REARM_US) return DropResult::Pending;
  const uint32_t observed = s.passages - (beamJobPasses + detectedDrops);
  if (!s.ready) return DropResult::NotClear;
  if (!observed) {
    if (allowInertRetries &&
        uint32_t(micros() - opticalDoneUs) < dwellUs + Beam::REARM_US + RETRY_GUARD_US)
      return DropResult::Pending;
    return DropResult::None;
  }
  if (observed != 1 && !(DisplaySettings::BEAM_DEMO_DEFAULT && observed == 2)) return DropResult::NotClear;
  if (int32_t(s.lastPassUs - (opticalDoneUs + dwellUs)) > 0) return DropResult::Late;
  return observed == 2 ? DropResult::Two : DropResult::One;
}
// SERVICE. Only an accepted crossing advances the piece count. A clean miss
// can advance the attempt index. Keep the original piece and bowl baselines.
void serviceSettledDrop(DropResult result);
// CHECKING transitions: a valid pair credits two, so with three requested only one remains.
// An accepted pair beyond this canister's target raises EXTRA PIECE and stops the group.
void serviceSettledDrop(DropResult result) {
  switch (result) {
    case DropResult::Pending: return;
    case DropResult::None: {
      if (!allowInertRetries || nudgeAttempt >= Link::MAX_DEMO_ATTEMPTS) {
        enterAlarm("NO DROP / CHECK PATH"); return;
      }
      float gain = 0;
      if (!beamOnlyJob && haveItemBaseline && HW::bowlGainConfirmed(itemBaseline, stateStartMs, gain)) {
        enterAlarm("GAIN WITHOUT BEAM"); return;
      }
      if (!beamOnlyJob && requestedQty > 1) {
        HW::WeightWindow now{};
        if (!haveItemBaseline || !HW::captureBowlBaseline(now) ||
            int32_t(now.firstAt - stateStartMs) < 0 || now.continuity != itemBaseline.continuity) {
          enterAlarm("SCALE NOT READY"); return;
        }
      }
      beginOpticalMove();
      return;
    }
    case DropResult::Late: enterAlarm("LATE BEAM CROSSING"); return;
    case DropResult::NotClear: enterAlarm("BEAM NOT CLEAR"); return;
    case DropResult::One: case DropResult::Two: break;
  }
  creditPassages(result == DropResult::Two ? 2 : 1);
  if (detectedDrops > requestedQty) { enterAlarm("EXTRA PIECE"); return; }
  if (detectedDrops < requestedQty) { nudgeAttempt = 0; beginOpticalMove(); return; }
  if (DisplaySettings::BEAM_DEMO_DEFAULT && batchCount && batchNext < batchCount) {
    beginGroupHandoff();
    return;
  }
  if (beamOnlyJob || requestedQty == 1) { showDoseReady(); return; }
  state = ST_WEIGHING;
  stateStartMs = millis();
  tft.fillScreen(COL_BG);
  drawTitle("Checking bowl");
  centerText("Beam count reached", 82, 2, COL_TEXT);
  centerText("Waiting for weight gain", 120, 2, COL_TEXT);
  drawHint("Leave bowl untouched. BACK: inspect");
}
// Lab 8 checker/service pair: checkSettledDrop() classifies the snapshot and elapsed time.
// serviceSettledDrop() applies the result. checkOpticalJob() checks Stop and faults first.
void checkingLoop(BtnEvent e) {
  const Beam::Snapshot s = Beam::snapshot();
  observePickupPassages(s);
  if (!serviceOpticalJob(checkOpticalJob(e, s))) return;
  serviceSettledDrop(checkSettledDrop(s));
}

bool checkReminderDue() { return int32_t(millis() - reminderAt) >= 0; }
void showReminder(const char *title) {
  reminderAt = millis() + REMINDER_MS;
  drawTitleColor(title, COL_WARN);
}
// Optional scale-enabled state. This corroborates a multi-item delivery against an empty-bowl
// baseline. The default beam-only route skips it.
void weighingLoop(BtnEvent e) {
  if (!serviceOpticalJob(checkOpticalJob(e, Beam::snapshot()))) return;
  if (millis() - stateStartMs >= WEIGHT_TIMEOUT_MS) {
    enterAlarm("SCALE UNCONFIRMED"); return;
  }
  float gain = 0;
  if (gotEmptyWindow && HW::bowlGainConfirmed(emptyWindow, stateStartMs, gain)) {
    confirmedBowlGain = gain;
    showDoseReady();
  }
}

// SERVICE. This is the operator's report that the bowl was cleared.
void acknowledgePickup(const char *how) {
  HW::stop();
  activeJob = false;
  if (batchCount && batchNext >= batchCount) {
    if (prefs.putBool("batch", false) != 1) { enterAlarm("STORAGE ERROR"); return; }
    batchCount = 0;
    batchNext = 0;
  }
  if (prefs.putBool("pending", false) != 1) { enterAlarm("STORAGE ERROR"); return; }
  pendingInspection = false;
  clearPickupWatch();
  // Pickup is a fresh physical check. In a demo it can arm the next canister
  // in the SAME queued group only; a future scheduled demo needs its own arm.
  if (DisplaySettings::BEAM_DEMO_DEFAULT || (beamOnlyJob && !(batchCount && batchNext < batchCount))) invalidateScheduledBowl();
  else armScheduledBowl();
  batchWaitMs = millis();
  struct tm t {};
  if (!calibrationDose && HW::clockNow(t)) {
    const time_t stamp = mktime(&t);
    if (stamp > 0) {
      lastTaken = uint64_t(stamp);
      prefs.putULong64("clearedAt", lastTaken);
    }
  }
  Serial.printf("PICKUP/ACK: %s. Ingestion is unverified.\n", how);
  enterIdle();
}
void waitingLoop(BtnEvent e) {
  if (!serviceOpticalJob(checkOpticalJob(e, Beam::snapshot()))) return;
  if (freshOpticalSelect(e)) {
    if (!beamOnlyJob && requestedQty > 1 && !HW::bowlReturnedToBaseline(emptyWindow, stateStartMs, confirmedBowlGain)) {
      drawHintColor("Empty bowl, wait for scale, then SELECT", COL_WARN);
      return;
    }
    if (const char *err = beamFault(Beam::snapshot(), true)) { enterAlarm(err); return; }
    countConfirmed = true;
    acknowledgePickup("operator counted the items and confirmed the bowl is empty");
    return;
  }
  if (checkReminderDue()) showReminder("Empty the bowl");
}

// Show the subsystem that raised the alarm. A missed beam may still mean an
// object reached the bowl, so always inspect before acknowledging a miss.
const char *inspectionAdvice(const char *msg) {
  if (!strcmp(msg, "BOWL NOT ARMED"))
    return "For next due time: Menu > Arm empty bowl";
  if (!strcmp(msg, "TEST BEAM IN SETUP"))
    return "Calibration > Check outlet beam; use one test piece";
  if (!strcmp(msg, "NO DROP / CHECK PATH") || !strcmp(msg, "NO DROP / TIMED OUT"))
    return "Count bowl contents; inspect chute and beam";
  if (!strcmp(msg, "BEAM / MOVE REJECTED"))
    return "Inspect beam, wheel and motor link";
  if (!strcmp(msg, "EXTRA PIECE"))
    return "Count and clear the bowl before continuing";
  if (DisplaySettings::BEAM_DEMO_DEFAULT && !strcmp(msg, "LATE OR EXTRA DROP"))
    return "Possible extra piece; inspect bowl and chute";
  if (strstr(msg, "BEAM") || strstr(msg, "EXTRA DROP"))
    return "Check outlet alignment; inspect bowl and chute";
  if (!strcmp(msg, "WHEEL NOT SET UP"))
    return "Check selected canister, encoder and motor board";
  if (strstr(msg, "SCALE"))
    return "Scale check failed; inspect bowl and load cell";
  return "Inspect bowl and chute";
}
// Fault entry service: send STOP, retain the inspection requirement for an interrupted delivery
// and draw the specific reason. Acknowledging this page does not replay the cancelled motion.
void enterAlarm(const char *msg) {
  const bool groupInspection = DisplaySettings::BEAM_DEMO_DEFAULT && batchCount > 1;
  invalidateScheduledBowl();
  HW::stop();
  activeJob = false;
  state = ST_ALARM;
  stateStartMs = millis();
  if (batchCount) {
    pendingInspection = true;
    if (prefs.putBool("pending", true) != 1) storageReady = false;
    discardRemainingBatch(msg);
  }
  strlcpy(alarmMsg, msg, sizeof(alarmMsg));
  armOpticalPrompt();
  tft.fillScreen(COL_BG);
  drawTitleColor("Check dispenser", COL_WARN);
  tft.fillRoundRect(10, 60, 300, 62, 12, COL_WARN);
  centerText(alarmMsg, 82, strlen(alarmMsg) <= 24 ? 2 : 1, COL_HI_TEXT);
  const char *advice = inspectionAdvice(alarmMsg);
  centerText(advice, 150, strlen(advice) <= 25 ? 2 : 1, COL_TEXT);
  if (groupInspection || nudgeAttempt) {
    char label[40];
    if (!strcmp(alarmMsg, "EXTRA PIECE")) {
      snprintf(label, sizeof(label), "C%u: %u detected / %u requested", activeWheel, detectedDrops, requestedQty);
      centerText(label, 177, 1, COL_TEXT);
      Serial.println(label);
      if (groupInspection) {
        snprintf(label, sizeof(label), "Group: %u detected / %u requested", groupConfirmedPieces, groupRequestedPieces);
        centerText(label, 194, 1, COL_HINT);
        Serial.println(label);
      }
    } else if (groupInspection) {
      snprintf(label, sizeof(label), "Group passages accepted: %u / %u", groupConfirmedPieces, groupRequestedPieces);
      centerText(label, 182, 1, COL_HINT);
    } else {
      snprintf(label, sizeof(label), "Passages accepted: %u / %u", detectedDrops, requestedQty);
      centerText(label, 182, 1, COL_HINT);
    }
  }
  drawHint("Clear bowl and chute, then SELECT. See USB HELP.");
  Serial.printf("ALARM: %s. Inspect physically. No automatic retry.\n", alarmMsg);
}
void alarmLoop(BtnEvent e) {
  if (e == BTN_LONG || backHeld() || !freshOpticalSelect(e)) return;
  if (!storageReady) {
    drawHintColor("Storage invalid. Resolve before dispensing.", COL_WARN);
    return;
  }
  if (pendingInspection) {
    if (!HW::linkReady() || !HW::linkAlive()) {
      drawHintColor("Waiting for stopped motor. Check and retry.", COL_WARN);
      return;
    }
    if (!Beam::snapshot().ready) {
      drawHintColor("Clear beam and inspect chute before SELECT.", COL_WARN);
      return;
    }
    if (prefs.putBool("pending", false) != 1) {
      drawHintColor("Storage failed. Inspection still required.", COL_WARN);
      return;
    }
    pendingInspection = false;
    clearPickupWatch(); // Operator has explicitly cleared the inspected bowl and chute.
  }
  clockWentBackward = false;
  Serial.println("Operator confirmed inspection. No further move requested.");
  enterIdle();
}
