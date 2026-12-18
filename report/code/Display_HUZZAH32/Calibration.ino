// Commissioning panel. The cover-edge tests use one inert dummy. Only MENU resumes schedules.
// Commissioning state. benchAction tracks the current bench operation independently of the dose
// state. A knob choice names the test. A Select event starts it and Back requests a stop.
enum BenchAction {
  BENCH_IDLE, BENCH_STEP, BENCH_SPIN, BENCH_JOG, BENCH_ROCK, BENCH_ROCK2,
  BENCH_FIRST_ROCK, BENCH_WAIT_FOR_STEP, BENCH_SEQUENCE_STEP,
  BENCH_STEPROCK_HOLD, BENCH_WAIT_FOR_FINAL_ROCK, BENCH_FINAL_ROCK,
  BENCH_EDGE, BENCH_EDGE_RETRY, BENCH_WEIGH_BACKOFF, BENCH_WEIGH_FINISH,
  BENCH_EDGE_DRY, BENCH_EDGE_DRY_HOLD, BENCH_EDGE_DRY_RETRY,
  BENCH_BEAM_CHECK
};
void benchStart(BenchAction action);
bool isRockAction(BenchAction action);
static BenchAction benchAction = BENCH_IDLE;
static bool benchAck = false;
static uint32_t benchStartedAt, benchLastAck, panelLastDraw;
static int benchChoice = -1;
static int32_t benchEncoder;
static float edgeBaseline, edgeMargin;
static bool edgeSawGain;
static bool edgeBindReported;
enum class BeamTestResult { Untested, Passed, Failed };
static BeamTestResult beamTest = BeamTestResult::Untested;
static Beam::Snapshot proofStart{};
static bool proofWasClear = true;
constexpr uint32_t BEAM_PROOF_TIMEOUT_MS = 30000;
bool beamProven() { return beamTest == BeamTestResult::Passed; }
// A hand-drop check is optional on the inert prototype. The live beam state and
// counters are independently rechecked immediately before each optical move.
bool beamTestAllowsDispense() {
  return benchAction != BENCH_BEAM_CHECK &&
         (beamProven() || (DisplaySettings::BEAM_DEMO_DEFAULT && beamTest == BeamTestResult::Untested));
}
const char *beamTestLabel() {
  if (benchAction == BENCH_BEAM_CHECK) return "testing";
  if (beamProven()) return "passed";
  if (beamTest == BeamTestResult::Failed) return "failed";
  return DisplaySettings::BEAM_DEMO_DEFAULT ? "untested" : "needed";
}
static char benchNote[48];
static bool showPanelTare = false;
static const char *const calibrationChoices[] = {
  "STOP motor", "STEP 60 degrees", "TARE empty tray", "Check outlet beam",
  "Dispense 1 test piece", "Dispense 2 test pieces", "Open main menu"
};
constexpr int CALIBRATION_CHOICES = sizeof(calibrationChoices) / sizeof(calibrationChoices[0]);
static struct {
  char text[52];
  uint8_t size;
} panelCache[7];

void setupNote(const char *text) {
  showPanelTare = false;
  snprintf(benchNote, sizeof(benchNote), "%s", text);
  Serial.println(text);
}

// Calibration entry service. It issues STOP, discards the single-use bowl confirmation and
// pauses the scheduled-dose dispatcher while the panel is open.
void openCalibration() {
  showPanelTare = false;
  invalidateScheduledBowl();
  HW::stop();
  inCalibration = true;
  calibrationDose = false;
  activeJob = false;
  state = ST_IDLE;
  benchAction = BENCH_IDLE;
  benchChoice = -1;
  benchEncoder = 0;
  panelLastDraw = millis() - 500;
  memset(panelCache, 0, sizeof(panelCache));
  snprintf(benchNote, sizeof(benchNote), "%s",
           pendingInspection ? "Select a dispense test to inspect" :
           DisplaySettings::BEAM_DEMO_DEFAULT ? "Open main menu for Dispense now" : "Start with Check outlet beam (12 V off)");
  tft.fillScreen(COL_BG);
  drawTitle("Calibration");
  drawHint("Knob: choose   SELECT: run   BACK: stop   USB: HELP");
}

void benchStop(const char *message) {
  HW::stop();
  benchAction = BENCH_IDLE;
  setupNote(message);
}

// SERVICE. Run a supervised hand-drop diagnostic independently of the live passage counter.
void startBeamCheck() {
  if (!inCalibration || calibrationDose || activeJob || state != ST_IDLE || batchCount ||
      benchAction != BENCH_IDLE || backHeld()) {
    Serial.println("BEAM needs idle Calibration. Release BACK and finish any job first.");
    return;
  }
  if (beamProven()) beamTest = BeamTestResult::Untested;
  proofStart = Beam::snapshot();
  if (!proofStart.ready) {
    beamTest = BeamTestResult::Failed;
    setupNote("BEAM: align and clear chute, then try BEAM");
    return;
  }
  HW::stop();
  benchStartedAt = millis();
  proofWasClear = true;
  benchAction = BENCH_BEAM_CHECK;
  setupNote("BEAM: pass ONE inert piece by hand; motor off");
}

// EVENT CHECKER / SERVICE. An idle HIGH alone may also mean an unplugged receiver.
// Compare the latest lifetime counters with the snapshot taken at the start of the test.
// Only one qualified crossing followed by a clear outlet passes the diagnostic.
void failBeamCheck(const char *message) {
  beamTest = BeamTestResult::Failed;
  benchStop(message);
}
void serviceBeamCheck() {
  const auto s = Beam::snapshot();
  if (proofWasClear != s.clear) {
    Serial.println(s.clear ? "BEAM clear" : "BEAM blocked");
    proofWasClear = s.clear;
  }
  const uint32_t count = s.passages - proofStart.passages;
  if (backHeld()) benchStop("BEAM check cancelled");
  else if (s.stuck) failBeamCheck("BEAM blocked: clear chute and align sensor");
  else if (s.glitches != proofStart.glitches) failBeamCheck("BEAM noisy: check alignment and wiring");
  else if (count > 1) failBeamCheck("BEAM saw extra crossings: retry with one piece");
  else if (millis() - benchStartedAt >= BEAM_PROOF_TIMEOUT_MS)
    failBeamCheck("BEAM: no clean passage in 30s; check alignment");
  else if (count == 1 && s.ready) {
    beamTest = BeamTestResult::Passed;
    benchStop("BEAM PASS: one crossing; remove test piece");
  }
}

bool isRockAction(BenchAction action) {
  return action == BENCH_ROCK || action == BENCH_ROCK2 || action == BENCH_FIRST_ROCK || action == BENCH_FINAL_ROCK;
}

bool isDryEdgeAction() {
  return benchAction == BENCH_EDGE_DRY || benchAction == BENCH_EDGE_DRY_HOLD ||
         benchAction == BENCH_EDGE_DRY_RETRY;
}

void benchStart(BenchAction action) {
  if (pendingInspection || !storageReady) {
    setupNote("Inspect pending job/storage via MENU");
    return;
  }
  if (benchAction != BENCH_IDLE) {
    setupNote("Motor busy; use STOP to cancel");
    return;
  }
  if (backHeld()) {
    setupNote("Release BACK before a motor test");
    return;
  }
  bool started;
  if (action == BENCH_EDGE) {
    started = HW::startEdgeTest(edgeBaseline, edgeMargin);
    edgeSawGain = false;
    if (!started) {
      setupNote("Need idle C1 + stable tared empty bowl");
      return;
    }
  } else if (action == BENCH_EDGE_DRY)
    started = HW::startEdgeDry();
  else if (isRockAction(action))
    started = action == BENCH_ROCK2 ? HW::startBenchRock2() : HW::startBenchRock();
  else if (action == BENCH_JOG)
    started = HW::startBenchJog();
  else
    started = HW::startBench(action == BENCH_SPIN);
  if (!started) {
    setupNote("Busy or C1 unavailable; send STATUS");
    return;
  }
  benchAction = action;
  if (action == BENCH_EDGE || action == BENCH_EDGE_DRY)
    edgeBindReported = false;
  benchAck = false;
  benchStartedAt = millis();
  benchLastAck = benchStartedAt;
  if (action == BENCH_EDGE_DRY)
    setupNote("EDGEDRY: watch C1 at the cover edge");
  else if (action == BENCH_EDGE)
    setupNote("EDGETEST: creeping toward the cover");
  else if (action == BENCH_FIRST_ROCK)
    setupNote("STEPROCK: starting first rock");
  else if (action == BENCH_SEQUENCE_STEP)
    setupNote("STEPROCK: starting forward step");
  else if (action == BENCH_FINAL_ROCK)
    setupNote("STEPROCK: starting final rock");
  else if (action == BENCH_ROCK)
    setupNote("C1 jitter pattern requested");
  else if (action == BENCH_ROCK2)
    setupNote("ROCK2: 90 degrees back and return");
  else if (action == BENCH_JOG)
    setupNote("C1 one 15-degree jog requested");
  else
    setupNote(action == BENCH_SPIN ? "C1 spinning; BACK or STOP ends run" : "C1 forward step requested");
}

// Called by the serial service after normalization. Scale and clock commands stay in Hardware.cpp.
// SERVICE. Both the panel and Serial stage the same supervised test. Only a
// fresh physical SELECT at the empty-bowl prompt can start the first move.
// This stages the same optical dose routine used elsewhere. The calibration STEP menu action
// is a different motor-only diagnostic and does not represent one dispensed piece.
bool requestOpticalTest(uint8_t qty) {
  if (qty < 1 || qty > MAX_PIECES_PER_DOSE || !inCalibration || calibrationDose ||
      state != ST_IDLE || activeJob || batchCount || benchAction != BENCH_IDLE || backHeld()) {
    setupNote("Finish the current test and release BACK");
    return false;
  }
  if (!beamTestAllowsDispense() && !pendingInspection) {
    setupNote("First select Check outlet beam");
    return false;
  }
  calibrationQty = qty;
  calibrationDose = true;
  Serial.printf("C1 optical request x%u. Check the bowl on screen. Schedules paused.\n", qty);
  return true;
}

bool handleSetupCommand(const char *line) {
  if (!strcmp(line, "STATUS")) {
    Serial.printf("Pickup reminder: %u beam crossings in this bowl; ", unsigned(pickupPieces));
    if (pickupWatch.watching()) {
      const uint32_t elapsed = millis() - pickupWatch.lastDropAt();
      const uint32_t left = elapsed < PickupReminder::WAIT_MS ? PickupReminder::WAIT_MS - elapsed : 0;
      Serial.printf("%lu seconds to check.\n", (unsigned long)((left + 999) / 1000));
    } else Serial.println("timer idle.");
    return false; // Continue to the normal board and scale diagnostics.
  }
  if (!strcmp(line, "HELP")) {
    Serial.println("PHONE STATUS shows the optional phone reminder setup and delivery status.");
    Serial.println("SETUP opens calibration from idle. MENU resumes normal schedules.");
    if (DisplaySettings::BEAM_DEMO_DEFAULT) {
      Serial.println("Beam-only prototype: Dispense now and all saved schedules count outlet crossings. No scale or bowl arming required.");
      Serial.println("Double drop: two clean crossings in one move count as two for the active canister. Over target: stop and inspect the bowl.");
      Serial.println("Schedules use the saved days, local time, canister and quantity. Use inert pieces only. Calibration > Check outlet beam is optional at startup.");
    } else Serial.println("Scheduled beam demo: enable Inert demo retries, then Arm empty bowl before the due minute.");
    Serial.println("BEAM LIVE automatically reports the chute state, crossings and glitches on USB.");
    Serial.println("BEAM: no motion. With 12 V off, pass one inert piece through the chute after the prompt.");
    Serial.printf("DISPENSE or BEAM 1..6: supervised C1 inert test. Up to %u moves of %u degrees per item. Inspect bowl after a miss at the limit or a %lu-second timeout.\n",
                  unsigned(Link::MAX_DEMO_ATTEMPTS), unsigned(Link::dispenseStepDegrees(1)), (unsigned long)(Link::DEMO_PIECE_TIMEOUT_MS / 1000UL));
    Serial.println(DisplaySettings::USE_SCALE_IN_INERT_TESTS ?
      "Multi-item tests also check the scale. STOP or BACK cancels." :
      "Inert test: beam only. No tare needed. Count and empty the bowl yourself. STOP or BACK cancels.");
    Serial.printf("EDGEDRY: supervised motor/encoder test only. With drive off, position one inert dummy about "
                  "10 degrees before the cover edge. Watch C1 creep at %u deg/s toward +%u degrees. "
                  "On a slowdown it backs off %u degrees, settles for %u ms, waits %lu ms and tries once more. "
                  "Inspect the pocket and outlet yourself. STOP or BACK cancels.\n",
                  unsigned(Link::EDGE_CREEP_DEG_PER_SEC), unsigned(Link::EDGE_FORWARD_DEGREES),
                  unsigned(Link::EDGE_BACKOFF_DEGREES), unsigned(Link::EDGE_QUIET_MS), (unsigned long)Link::NUDGE_WAIT_MS);
    Serial.printf("STEPROCK: empty wheel C1, ROCK once, step forward %u degrees, wait %lu ms after the step settles, then ROCK once. No scale needed.\n",
                  unsigned(Link::STEP_DEGREES), (unsigned long)Link::NUDGE_WAIT_MS);
    Serial.printf("Empty wheel C1: ROCK sweeps back 180 degrees and returns with short reversals (%u degrees total). Targets from the start (degrees):",
                  Link::benchRockTravelDegrees());
    for (int target : Link::BENCH_ROCK_TARGETS) Serial.printf(" %d", target);
    Serial.printf(".\nJOG15 (forward 15 degrees), STEP (forward %u degrees), SPIN (continuous), STOP.\n",
                  unsigned(Link::STEP_DEGREES));
    Serial.printf("ROCK2: empty wheel C1. Sweep back 90 degrees and return with short reversals (%u degrees total). "
                  "Full drive in cruise, slowing at each endpoint. STOP cancels.\n",
                  Link::benchRockTravelDegrees(Link::ROCK2));
    return false;
  }
  if (!strcmp(line, "SETUP")) {
    if (!inCalibration && state == ST_IDLE && !batchCount && !activeJob)
      openCalibration();
    Serial.println(inCalibration ? "Calibration: schedules paused." : "Finish the current operation first.");
    return true;
  }
  if (!strcmp(line, "BEAM")) {
    startBeamCheck();
    return true;
  }
  if (benchAction == BENCH_BEAM_CHECK && strcmp(line, "STOP") && strcmp(line, "STATUS")) {
    Serial.println("Beam test in progress. Motor remains stopped. Send STOP to cancel.");
    return true;
  }
  if (!strcmp(line, "STOP")) {
    if (inCalibration && (!calibrationDose || state == ST_IDLE)) {
      calibrationDose = false;
      benchStop("STOP requested. Check C1 idle.");
    } else if (activeJob || batchCount || state == ST_BOWL_READY)
      enterAlarm("STOPPED / INSPECT");
    else
      HW::stop();
    return true;
  }
  if (!strcmp(line, "DISPENSE") || !strncmp(line, "DELTA", 5) || !strncmp(line, "BEAM ", 5)) {
    uint8_t qty = 1;
    if (strcmp(line, "DISPENSE")) {
      const size_t prefix = !strncmp(line, "BEAM ", 5) ? 5 : 6;
      if (strlen(line) != prefix + 1 || line[prefix - 1] != ' ' || line[prefix] < '1' || line[prefix] > '0' + MAX_PIECES_PER_DOSE) {
        Serial.println("Use DISPENSE or BEAM 1 through BEAM 6.");
        return true;
      }
      qty = uint8_t(line[prefix] - '0');
    }
    requestOpticalTest(qty);
    return true;
  }
  if ((calibrationDose || activeJob || state == ST_BOWL_READY) &&
      (!strcmp(line, "TARE") || !strncmp(line, "CAL ", 4) || !strcmp(line, "VERIFY"))) {
    Serial.println("Finish or stop the dispense test before changing the scale.");
    return true;
  }
  BenchAction action = BENCH_IDLE;
  if (!strcmp(line, "STEP")) action = BENCH_STEP;
  else if (!strcmp(line, "STEPROCK")) action = BENCH_FIRST_ROCK;
  else if (!strcmp(line, "SPIN")) action = BENCH_SPIN;
  else if (!strcmp(line, "JOG15")) action = BENCH_JOG;
  else if (!strcmp(line, "ROCK")) action = BENCH_ROCK;
  else if (!strcmp(line, "ROCK2")) action = BENCH_ROCK2;
  else if (!strcmp(line, "EDGETEST")) {
    Serial.println("Weight-driven retries retired. Use EDGEDRY for motor setup, or DISPENSE with the beam.");
    return true;
  }
  else if (!strcmp(line, "EDGEDRY")) action = BENCH_EDGE_DRY;
  if (action != BENCH_IDLE) {
    if (calibrationDose)
      Serial.println("Finish the current dispense test or inspection first.");
    else if (inCalibration)
      benchStart(action);
    else
      Serial.println("Enter SETUP from idle for a bench test.");
    return true;
  }
  if (strcmp(line, "MENU"))
    return false;
  if (!inCalibration) {
    Serial.println("Already in normal operation.");
    return true;
  }
  if (calibrationDose) {
    Serial.println("Finish the current dispense test or inspection before MENU.");
    return true;
  }
  if (benchAction != BENCH_IDLE || !HW::linkReady()) {
    setupNote("MENU: finish motor/beam test; check motor link");
    return true;
  }
  if (DisplaySettings::BEAM_DEMO_DEFAULT) HW::cancelOptionalScaleMeasurement();
  else if (!DisplaySettings::USE_SCALE_IN_INERT_TESTS) HW::cancelTare();
  if (HW::scaleSampling()) {
    setupNote("Finish requested scale measurement; retry MENU");
    return true;
  }
  // The current minute belongs to commissioning, even when it has a saved schedule.
  struct tm t {};
  if (HW::clockNow(t))
    lastObservedMinute = minuteKey(t);
  inCalibration = false;
  Serial.println(DisplaySettings::BEAM_DEMO_DEFAULT ? "Calibration closed. Saved inert-piece schedules are live." :
                 "Calibration closed. Normal schedules resume.");
  if (!storageReady)
    enterAlarm("STORAGE ERROR");
  else if (pendingInspection)
    enterAlarm("RESTART / INSPECT");
  else
    enterSettings();
  return true;
}

// SERVICE: apply edge-test feedback and keep the stopped job during its backoff hold.
void serviceEdgeFeedback(uint32_t now) {
  const bool dry = isDryEdgeAction();
  const bool weighing = benchAction == BENCH_WEIGH_BACKOFF || benchAction == BENCH_WEIGH_FINISH;
  if (backHeld()) {
    benchStop("Edge test stopped; inspect wheel and outlet");
    return;
  }
  if (HW::jobFresh() && (HW::status.fault || HW::status.phase == 4)) {
    char text[48];
    snprintf(text, sizeof(text), "%s: %s; inspect C1", dry ? "EDGEDRY" : "EDGETEST", motionFaultName(HW::status.fault));
    benchStop(text);
    return;
  }
  if (!HW::wheelConfigured(1) || (!dry && !HW::scaleReady())) {
    benchStop(dry ? "EDGEDRY: check C1 and link" : "EDGETEST: check scale/wheel; inspect");
    return;
  }
  const uint32_t elapsed = now - benchStartedAt;
  if (benchAction == BENCH_EDGE_DRY_HOLD) {
    if (!HW::jobFresh() || HW::status.phase != 3 || HW::status.indexed != Link::EDGE_BACKED_OFF ||
        elapsed >= Link::NUDGE_WAIT_MS + ACK_TIMEOUT_MS) {
      benchStop("EDGEDRY: interrupted during pause; inspect");
    } else if (elapsed >= Link::NUDGE_WAIT_MS) {
      if (!HW::retryEdgeDry(benchStartedAt)) {
        benchStop("EDGEDRY: retry cancelled; inspect C1");
        return;
      }
      benchAction = BENCH_EDGE_DRY_RETRY;
      benchStartedAt = benchLastAck = now;
      benchAck = false;
      setupNote("EDGEDRY: one slow retry");
    }
    return;
  }
  float grams;
  if (!weighing) {
    // Remember a possible drop even if its weight subsequently disappears.
    if (!dry && HW::stableWeightSince(benchStartedAt, grams) && grams - edgeBaseline > edgeMargin)
      edgeSawGain = true;
    if (HW::jobFresh()) {
      const auto &s = HW::status;
      benchEncoder = s.encoder;
      if (s.phase == 3) {
        const bool firstPass = benchAction == BENCH_EDGE || benchAction == BENCH_EDGE_DRY;
        const bool backedOff = firstPass && s.indexed == Link::EDGE_BACKED_OFF;
        if (!backedOff && s.indexed != Link::EDGE_FINISHED) {
          benchStop("Unexpected edge stop; inspect C1");
          return;
        }
        benchStartedAt = now;
        if (dry) {
          if (backedOff) {
            benchAction = BENCH_EDGE_DRY_HOLD;
            setupNote("EDGEDRY: backed off; holding for retry");
          } else {
            benchStop(firstPass ? "EDGEDRY: no slowdown detected; inspect outlet"
                                : "EDGEDRY: retry complete; inspect outlet");
          }
        } else {
          benchAction = backedOff ? BENCH_WEIGH_BACKOFF : BENCH_WEIGH_FINISH;
          setupNote(backedOff ? "Backed off; checking bowl before retry" : "Travel complete; checking bowl");
        }
        return;
      }
      if (s.phase == 1) {
        if (s.indexed == Link::EDGE_BIND_DETECTED && !edgeBindReported) {
          edgeBindReported = true;
          setupNote(dry ? "EDGEDRY: JAM suspected; backing off" : "EDGETEST: JAM suspected; backing off");
        }
        benchAck = true;
        benchLastAck = now;
      } else if (benchAck || s.phase != 0) {
        benchStop("Unexpected motor state; inspect C1");
        return;
      }
    }
    if ((!benchAck && elapsed >= ACK_TIMEOUT_MS) || (benchAck && now - benchLastAck >= 300) ||
        elapsed >= BENCH_EDGE_TIMEOUT_MS)
      benchStop("Edge test timeout; inspect C1");
    return;
  }
  const uint8_t expected = benchAction == BENCH_WEIGH_BACKOFF ? Link::EDGE_BACKED_OFF : Link::EDGE_FINISHED;
  if (!HW::jobFresh() || HW::status.phase != 3 || HW::status.indexed != expected ||
      elapsed >= WEIGHT_TIMEOUT_MS) {
    benchStop("EDGETEST: no reliable drop check; inspect");
    return;
  }
  if (!HW::stableWeightSince(benchStartedAt, grams) || !isfinite(grams))
    return;
  const float gain = grams - edgeBaseline;
  if (gain < -edgeMargin) {
    benchStop("EDGETEST: bowl moved; inspect");
    return;
  }
  if (gain > edgeMargin)
    edgeSawGain = true;
  if (elapsed < Link::NUDGE_WAIT_MS || !HW::sampleSince(benchStartedAt + Link::NUDGE_WAIT_MS))
    return;
  if (gain > 3 * edgeMargin) {
    Serial.printf("EDGETEST stable gain %.3f g; visually confirm the dummy.\n", gain);
    benchStop("EDGETEST: DROP detected; check bowl");
  } else if (edgeSawGain || fabsf(grams) > edgeMargin) {
    benchStop("EDGETEST: uncertain weight; inspect");
  } else if (benchAction == BENCH_WEIGH_FINISH) {
    benchStop("EDGETEST: NO DROP; inspect pocket/outlet");
  } else if (HW::retryEdgeTest(edgeBaseline, benchStartedAt)) {
    benchAction = BENCH_EDGE_RETRY;
    benchStartedAt = benchLastAck = now;
    benchAck = false;
    setupNote("EDGETEST: bowl empty; one slow retry");
  } else {
    benchStop("EDGETEST: retry check failed; inspect");
  }
}

enum class BenchReply { Pending, Moving, Settled, Fault, Unexpected };
BenchReply checkBenchReply();

// EVENT CHECKER: classify a fresh reply without issuing motor or screen commands.
BenchReply checkBenchReply() {
  if (!HW::jobFresh())
    return BenchReply::Pending;
  const Link::Status &reply = HW::status;
  if (reply.fault || reply.phase == 4)
    return BenchReply::Fault;
  if (benchAction != BENCH_SPIN && reply.phase == 3 && reply.indexed == 1)
    return BenchReply::Settled;
  if (reply.phase == (benchAction == BENCH_SPIN ? 2 : 1))
    return BenchReply::Moving;
  return benchAck || reply.phase != 0 ? BenchReply::Unexpected : BenchReply::Pending;
}

// EVENT CHECKER: test acknowledgement and travel deadlines without stopping the motor.
bool checkBenchTimeout(uint32_t now) {
  return (!benchAck && now - benchStartedAt >= ACK_TIMEOUT_MS) ||
      (benchAck && now - benchLastAck >= 300) ||
      ((benchAction == BENCH_STEP || benchAction == BENCH_SEQUENCE_STEP) &&
       now - benchStartedAt >= BENCH_POCKET_TIMEOUT_MS) ||
      (benchAction == BENCH_JOG && now - benchStartedAt >= BENCH_JOG_TIMEOUT_MS) ||
      (isRockAction(benchAction) && now - benchStartedAt >= BENCH_ROCK_TIMEOUT_MS);
}

// SERVICE: advance the bench sequence or finish the single move.
void serviceBenchSettled(uint32_t now) {
  benchEncoder = HW::status.encoder;
  if (benchAction == BENCH_FIRST_ROCK) {
    Serial.printf("STEPROCK: first rock settled at encoder %ld.\n", (long)benchEncoder);
    HW::stop();
    benchStartedAt = now;
    benchAction = BENCH_WAIT_FOR_STEP;
  } else if (benchAction == BENCH_SEQUENCE_STEP) {
    benchAction = BENCH_STEPROCK_HOLD;
    benchStartedAt = now;
    Serial.printf("STEPROCK: step settled at encoder %ld.\n", (long)benchEncoder);
    setupNote("STEPROCK: step done, waiting for rock");
  } else if (benchAction == BENCH_FINAL_ROCK) {
    Serial.printf("STEPROCK: final rock settled at encoder %ld.\n", (long)benchEncoder);
    benchStop("STEPROCK complete");
  } else if (benchAction == BENCH_ROCK || benchAction == BENCH_ROCK2) {
    const bool rock2 = benchAction == BENCH_ROCK2;
    Serial.printf("C1 %s done. Settled encoder %ld. Check that the wheel mark returned to its start.\n",
                  rock2 ? "ROCK2" : "ROCK", (long)benchEncoder);
    benchStop(rock2 ? "ROCK2 complete; check starting mark" : "Rock done; check starting mark");
  } else if (benchAction == BENCH_JOG) {
    Serial.printf("C1 JOG15 done (target 15 degrees), settled encoder %ld. Check the wheel mark.\n",
                  (long)benchEncoder);
    benchStop("Jog done; check mark at 15 degrees");
  } else {
    Serial.printf("C1 STEP complete, settled encoder %ld. Check for %u degrees forward.\n",
                  (long)benchEncoder, unsigned(Link::STEP_DEGREES));
    benchStop("Step complete; check wheel mark");
  }
}

// SERVICE: dispatch motor-only bench replies, timeouts, and sequence holds.
void serviceBenchFeedback() {
  if (benchAction == BENCH_IDLE)
    return;
  const uint32_t now = millis();
  if (benchAction == BENCH_BEAM_CHECK) {
    serviceBeamCheck();
    return;
  }
  if (!HW::linkAlive()) {
    benchStop("C1 link lost; inspect wheel");
    return;
  }
  if (benchAction == BENCH_EDGE || benchAction == BENCH_EDGE_RETRY ||
      benchAction == BENCH_WEIGH_BACKOFF || benchAction == BENCH_WEIGH_FINISH || isDryEdgeAction()) {
    serviceEdgeFeedback(now);
    return;
  }
  if (benchAction == BENCH_WAIT_FOR_STEP || benchAction == BENCH_STEPROCK_HOLD ||
      benchAction == BENCH_WAIT_FOR_FINAL_ROCK) {
    if (backHeld() || !HW::jobFresh() || HW::status.fault || !HW::wheelConfigured(1)) {
      benchStop("STEPROCK cancelled; check C1");
      return;
    }
    const uint32_t elapsed = now - benchStartedAt;
    const bool motionDone = HW::status.phase == 3 && HW::status.indexed == 1;
    if (benchAction == BENCH_STEPROCK_HOLD) {
      // Keep the stopped step under its existing command watchdog throughout the dwell.
      if (!motionDone || elapsed > Link::NUDGE_WAIT_MS + ACK_TIMEOUT_MS) {
        benchStop("STEPROCK interrupted during pause");
      } else if (elapsed >= Link::NUDGE_WAIT_MS) {
        HW::stop();
        benchStartedAt = now;
        benchAction = BENCH_WAIT_FOR_FINAL_ROCK;
      }
    } else if (elapsed >= ACK_TIMEOUT_MS) {
      benchStop("STEPROCK cancelled; C1 idle timed out");
    } else if (HW::linkReady()) {
      const BenchAction next = benchAction == BENCH_WAIT_FOR_STEP ? BENCH_SEQUENCE_STEP : BENCH_FINAL_ROCK;
      benchAction = BENCH_IDLE;
      benchStart(next);
    } else if (!motionDone) {
      benchStop("STEPROCK cancelled; unexpected motor state");
    }
    return;
  }
  switch (checkBenchReply()) {
  case BenchReply::Fault: {
    char fault[46];
    snprintf(fault, sizeof(fault), "C1 fault %u: %s", HW::status.fault, motionFaultName(HW::status.fault));
    benchEncoder = HW::status.encoder;
    benchStop(fault);
    return;
  }
  case BenchReply::Settled:
    serviceBenchSettled(now);
    return;
  case BenchReply::Moving:
    benchAck = true;
    benchLastAck = now;
    benchEncoder = HW::status.encoder;
    break;
  case BenchReply::Unexpected:
    benchStop("Unexpected motor state; inspect C1");
    return;
  case BenchReply::Pending:
    break;
  }
  if (checkBenchTimeout(now))
    benchStop("C1 timeout; inspect wheel and link");
}

void drawCalibrationLine(int row, const char *text, int size, uint16_t color) {
  auto &previous = panelCache[row];
  const int length = strlen(text);
  const int x = 10, y = 45 + row * 25;
  if (x + length * 6 * size > 320)
    size = 1;
  const bool resized = size != previous.size;
  if (!resized && !strcmp(text, previous.text))
    return;

  const int oldLength = strlen(previous.text);
  if (resized && oldLength)
    tft.fillRect(x, y, oldLength * 6 * previous.size, 8 * previous.size, COL_BG);
  tft.setTextSize(size);
  tft.setTextColor(color, COL_BG);
  // The built-in font has a fixed cell width. Opaque cells replace old digits in place.
  for (int i = 0; i < length; ++i) {
    if (resized || i >= oldLength || text[i] != previous.text[i]) {
      tft.setCursor(x + i * 6 * size, y);
      tft.print(text[i]);
    }
  }
  if (!resized && oldLength > length)
    tft.fillRect(x + length * 6 * size, y, (oldLength - length) * 6 * size, 8 * size, COL_BG);
  snprintf(previous.text, sizeof(previous.text), "%s", text);
  previous.size = size;
}

// Only changed characters are drawn. The rest of the menu keeps its original refresh rate.
void drawCalibrationBeam(const Beam::Snapshot &beam) {
  char line[52];
  snprintf(line, sizeof(line), "Beam %s / %s", beam.stuck ? "stuck" : beam.clear ? "clear" : "blocked",
           beamTestLabel());
  drawCalibrationLine(2, line, 2, COL_TEXT);
  snprintf(line, sizeof(line), "Passages %lu  |  Glitches %lu",
           (unsigned long)beam.passages, (unsigned long)beam.glitches);
  drawCalibrationLine(6, line, 1, COL_TEXT);
}

// Panel dispatcher: process stop and motor feedback first, then map the knob and Select to
// the chosen test. Optional tare, manual beam proof, and optical dose tests are distinct actions.
void calibrationLoop(BtnEvent e) {
  if (e == BTN_LONG) {
    if (showPanelTare) HW::cancelTare();
    benchStop("STOP requested. Check C1 idle.");
  }
  serviceBenchFeedback();
  const uint32_t now = millis();
  if (e == BTN_NONE && now - panelLastDraw < 400)
    return;
  panelLastDraw = now;
  const int choice = knobIndex(CALIBRATION_CHOICES, benchChoice);
  if (choice != benchChoice)
    Serial.printf("Panel knob: %s\n", calibrationChoices[choice]);
  benchChoice = choice;
  if (e == BTN_SHORT) {
    Serial.printf("Panel SELECT: %s\n", calibrationChoices[benchChoice]);
    // An optional tare must never trap the beam-only setup in the sampling screen.
    if (!DisplaySettings::USE_SCALE_IN_INERT_TESTS && benchChoice >= 3 && showPanelTare) {
      HW::cancelTare();
      showPanelTare = false;
    }
    if (benchChoice == 0) {
      if (showPanelTare) HW::cancelTare();
      benchStop("STOP requested. Check C1 idle.");
    } else if (showPanelTare && HW::tareResult() == HW::TareResult::Sampling) {
      // Duplicate tap during acquisition: keep showing the real result when it arrives.
    }
    else if (benchAction != BENCH_IDLE)
      setupNote("Test active; BACK to stop");
    else if (benchChoice == 3)
      startBeamCheck();
    else if (benchChoice == 4 || benchChoice == 5) {
      if (requestOpticalTest(benchChoice == 4 ? 1 : 2))
        return;
    } else if (benchChoice == 6) {
      handleSetupCommand("MENU");
      return;
    } else if (benchChoice == 1)
      benchStart(BENCH_STEP);
    else if (benchAction == BENCH_IDLE && HW::tareEmpty())
      showPanelTare = true;
    else
      setupNote("Tare busy; wait and retry");
  }
  char line[52];
  drawCalibrationLine(0, DisplaySettings::USE_SCALE_IN_INERT_TESTS ?
                      "Schedules paused" : "Paused - beam only (no tare)", 2, COL_HINT);
  struct tm t {};
  if (HW::clockNow(t))
    snprintf(line, sizeof(line), "RTC %02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  else
    snprintf(line, sizeof(line), "RTC unset / USB TIME");
  drawCalibrationLine(1, line, 2, COL_TEXT);
  const char *motor = "offline";
  if (HW::linkAlive()) {
    switch (HW::status.phase) {
      case 0: motor = "idle"; break;
      case 1: motor = isRockAction(benchAction) ? "rocking" : "indexing"; break;
      case 2: motor = "spinning"; break;
      case 3: motor = "done"; break;
      default: motor = "fault"; break;
    }
  }
  snprintf(line, sizeof(line), "C1 %s   Enc %ld", motor, (long)benchEncoder);
  drawCalibrationLine(3, line, strlen(line) > 24 ? 1 : 2, COL_TEXT);
  drawCalibrationLine(4, showPanelTare ? HW::tareMessage() : benchNote, 1, COL_HINT);
  drawCalibrationLine(5, calibrationChoices[benchChoice], 2, COL_TITLE);
}
