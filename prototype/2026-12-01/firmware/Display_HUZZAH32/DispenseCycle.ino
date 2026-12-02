// Common chute optical counter. Each move must yield exactly one complete beam
// break and restoration. The operator checks the visible count before another
// move. A beam crossing alone cannot distinguish two touching pieces.
static uint32_t beamJobPasses = 0, beamJobGlitches = 0, opticalDoneUs = 0;
static bool opticalSelectHeld = false;
constexpr uint32_t BOWL_CONFIRM_TIMEOUT_MS = 120000UL;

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
  if (newPasses > 1) return "EXTRA BEAM CROSSING";
  return nullptr;
}

// EVENT CHECKER. A scheduled job and a manual job use the same requirements.
const char *checkOpticalSetup(uint8_t wheel, uint8_t qty, const Beam::Snapshot &s) {
  if (wheel < 1 || wheel > 6 || qty < 1 || qty > 6) return "INVALID DOSE";
  if (pendingInspection) return "INSPECT BOWL";
  if (!storageReady) return "STORAGE ERROR";
  if (!HW::linkReady() || !HW::linkAlive()) return "LINK NOT READY";
  if (!HW::wheelConfigured(wheel)) return "WHEEL NOT SET UP";
  if (!beamProven()) return "TEST BEAM IN SETUP";
  if (!s.ready || s.stuck) return "CHECK BEAM PATH";
  return nullptr;
}

// SERVICE. Persist the inspection marker before asking for the bowl check.
// On a power interruption the job can never silently restart.
void startDispense(uint8_t wheel, uint8_t qty) {
  const Beam::Snapshot s = Beam::snapshot();
  // While the next scheduled canister waits for idle acknowledgement, the chute
  // still belongs to the completed canister. Never absorb a late pellet into a
  // fresh baseline, even if it has cleared the beam by the time we poll.
  if (batchCount && batchNext > 1) {
    if (const char *err = beamFault(s, true)) { enterAlarm(err); return; }
  }
  detectedDrops = 0;
  nudgeAttempt = 0;
  countConfirmed = false;
  activeJob = false;
  if (const char *err = checkOpticalSetup(wheel, qty, s)) {
    enterAlarm(err);
    return;
  }
  if (prefs.putBool("pending", true) != 1) {
    storageReady = false;
    enterAlarm("STORAGE ERROR");
    return;
  }
  pendingInspection = true;
  activeWheel = wheel;
  requestedQty = qty;
  beamJobPasses = s.passages;
  beamJobGlitches = s.glitches;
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
  drawHint("SELECT: bowl empty, start   BACK: cancel");
  Serial.printf("C%u x%u waiting for empty-bowl confirmation. Wheel has not moved.\n", wheel, qty);
}

// SERVICE. One first index only. The motor's existing profile is unchanged.
// Hardware verifies the beam counters again immediately before issuing motion.
void beginOpticalMove() {
  if (backHeld()) {
    enterAlarm("STOPPED / INSPECT");
    return;
  }
  const uint8_t piece = detectedDrops + 1;
  if (!beamProven() || !HW::beamNudge(activeWheel, piece, beamJobPasses + detectedDrops, beamJobGlitches)) {
    enterAlarm("BEAM / MOVE REJECTED");
    return;
  }
  activeJob = true;
  state = ST_DISPENSING;
  nudgeAttempt = 1;
  jobStartedMs = millis();
  tft.fillScreen(COL_BG);
  drawTitle("Dispensing");
  char label[40];
  snprintf(label, sizeof(label), "C%u   Item %u of %u", activeWheel, piece, requestedQty);
  centerText(label, 70, 2, COL_TEXT);
  centerText("Watching chute beam", 120, 2, COL_TEXT);
  drawHint("Hands off. BACK: stop and inspect");
  Serial.printf("C%u item %u/%u: one %u-degree move. Watching for one beam passage.\n",
                activeWheel, piece, requestedQty, Link::forwardTargetDegrees(activeWheel, 1));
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
  enum Kind { Wait, Settled, Fault } kind;
  const char *reason;
};
OpticalJobEvent checkOpticalJob(BtnEvent e, const Beam::Snapshot &s);
bool serviceOpticalJob(OpticalJobEvent ev);

// EVENT CHECKER. Back and faults take priority over DONE or SELECT.
OpticalJobEvent checkOpticalJob(BtnEvent e, const Beam::Snapshot &s) {
  if (e == BTN_LONG || backHeld()) return {OpticalJobEvent::Fault, "STOPPED / INSPECT"};
  if (!activeJob) return {OpticalJobEvent::Fault, "JOB LOST"};
  if (!HW::linkAlive()) return {OpticalJobEvent::Fault, "LINK LOST"};
  if (const char *err = beamFault(s, state == ST_REVIEW || state == ST_WAITING))
    return {OpticalJobEvent::Fault, err};
  const uint32_t elapsed = millis() - jobStartedMs;
  if (state == ST_DISPENSING && elapsed >= BENCH_POCKET_TIMEOUT_MS)
    return {OpticalJobEvent::Fault, "MOTION TIMEOUT"};
  if (!HW::jobFresh())
    return elapsed >= ACK_TIMEOUT_MS ? OpticalJobEvent{OpticalJobEvent::Fault, "NO MOTOR ACK"}
                                    : OpticalJobEvent{OpticalJobEvent::Wait, nullptr};
  if (HW::status.fault || HW::status.phase == 4)
    return {OpticalJobEvent::Fault, motionFaultName(HW::status.fault)};
  if (HW::status.phase == 3 && HW::status.indexed == 1)
    return {OpticalJobEvent::Settled, nullptr};
  if (state == ST_DISPENSING && HW::status.phase == 1 && HW::status.indexed == 0)
    return {OpticalJobEvent::Wait, nullptr};
  return {OpticalJobEvent::Fault, "UNEXPECTED MOTION"};
}
bool serviceOpticalJob(OpticalJobEvent ev) {
  if (ev.kind == OpticalJobEvent::Fault) enterAlarm(ev.reason);
  return ev.kind == OpticalJobEvent::Settled;
}

void dispensingLoop(BtnEvent e) {
  if (!serviceOpticalJob(checkOpticalJob(e, Beam::snapshot()))) return;
  opticalDoneUs = micros();
  state = ST_CHECKING;
  stateStartMs = millis();
  tft.fillRect(0, 104, 320, 46, COL_BG);
  centerText("Watching for late drops", 120, 2, COL_TEXT);
  Serial.printf("Wheel settled. Observing the common chute for %lu ms.\n",
                (unsigned long)Link::NUDGE_WAIT_MS);
}

void enterOpticalReview() {
  ++detectedDrops;
  state = ST_REVIEW;
  stateStartMs = millis();
  reminderAt = millis() + REMINDER_MS;
  armOpticalPrompt();
  tft.fillScreen(COL_BG);
  drawTitle("Count the items");
  char label[40];
  snprintf(label, sizeof(label), "Expect %u in the bowl", detectedDrops);
  centerText(label, 76, 2, COL_TEXT);
  centerText("Count before removing", 120, 2, COL_HINT);
  drawHint("SELECT: count matches    BACK: wrong count");
  Serial.printf("Beam passage %u/%u. Visually count %u in the bowl before SELECT.\n",
                detectedDrops, requestedQty, detectedDrops);
}
void checkingLoop(BtnEvent e) {
  const Beam::Snapshot s = Beam::snapshot();
  if (!serviceOpticalJob(checkOpticalJob(e, s))) return;
  const uint32_t dwellUs = Link::NUDGE_WAIT_MS * 1000UL;
  // The additional rearm interval lets a restoration just inside the window
  // qualify. The restoration's actual timestamp must still meet the cutoff.
  if (uint32_t(micros() - opticalDoneUs) < dwellUs + Beam::REARM_US) return;
  const uint32_t observed = s.passages - (beamJobPasses + detectedDrops);
  if (!s.ready || observed != 1) {
    enterAlarm(observed == 0 && s.ready ? "NO DROP / CHECK PATH" : "BEAM NOT CLEAR");
    return;
  }
  // Signed difference is rollover-safe here: the motion deadline plus dwell
  // is less than 15 seconds. A crossing during motion is allowed.
  if (int32_t(s.lastPassUs - (opticalDoneUs + dwellUs)) > 0) {
    enterAlarm("LATE BEAM CROSSING");
    return;
  }
  enterOpticalReview();
}

bool checkReminderDue() { return int32_t(millis() - reminderAt) >= 0; }
void showReminder(const char *title) {
  reminderAt = millis() + REMINDER_MS;
  drawTitleColor(title, COL_WARN);
}
void reviewLoop(BtnEvent e) {
  if (!serviceOpticalJob(checkOpticalJob(e, Beam::snapshot()))) return;
  if (!freshOpticalSelect(e)) {
    if (checkReminderDue()) showReminder("Count the items");
    return;
  }
  if (detectedDrops < requestedQty) {
    beginOpticalMove();
    return;
  }
  countConfirmed = true;
  state = ST_WAITING;
  stateStartMs = millis();
  reminderAt = millis() + REMINDER_MS;
  armOpticalPrompt();
  tft.fillScreen(COL_BG);
  drawTitle("Collect the items");
  centerText("Empty the fixed bowl", 89, 2, COL_TEXT);
  centerText("Leave bowl installed", 131, 2, COL_HINT);
  drawHint("SELECT: bowl is empty    BACK: inspect");
  Serial.println("Count confirmed. Remove items, then SELECT to confirm the bowl is empty.");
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
  if (countConfirmed && freshOpticalSelect(e)) {
    if (const char *err = beamFault(Beam::snapshot(), true)) { enterAlarm(err); return; }
    acknowledgePickup("operator counted the items and confirmed the bowl is empty");
    return;
  }
  if (checkReminderDue()) showReminder("Empty the bowl");
}

void enterAlarm(const char *msg) {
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
  centerText(alarmMsg, 82, 2, COL_HI_TEXT);
  centerText("Inspect bowl and chute", 150, 2, COL_TEXT);
  if (nudgeAttempt) {
    char label[40];
    snprintf(label, sizeof(label), "Passages accepted: %u / %u", detectedDrops, requestedQty);
    centerText(label, 182, 1, COL_HINT);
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
  }
  clockWentBackward = false;
  Serial.println("Operator confirmed inspection. No further move requested.");
  enterIdle();
}
