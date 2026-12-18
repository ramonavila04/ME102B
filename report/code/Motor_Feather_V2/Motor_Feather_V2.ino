// ME102B | MOTOR BOARD | Start with setup() and loop() at the end of this file.
// Follow one dispense move in this order:
//   checkControlFrame -> control -> startJob -> startSingleStep -> startDrive.
//   onTimer pulses the TB6612, onEncoder measures travel, and
//   servicePositionState reports DONE after the wheel stops moving.
// DONE confirms wheel motion only. The display checks the outlet beam for a drop.
// USB-C Feather ESP32 V2. Change wheel geometry, timeouts and speed in MotorSettings.h.
// One optical job belongs to one requested piece. The display explicitly requests
// each successive attempt at the selected canister’s angle. The motor never schedules a retry on its own.
#include <Arduino.h>
#include <math.h>
#include <soc/gpio_struct.h>
#include "MotorSettings.h"
#include "Transport.h"

#if defined(ARDUINO) && !defined(ARDUINO_ADAFRUIT_FEATHER_ESP32_V2)
#error "Select Adafruit Feather ESP32 V2 (USB-C) for the motor sketch."
#endif

namespace Motion {
using namespace MotorSettings;
// MOTOR OUTPUTS (A2, Motor driver). All bridges share the two direction pins and
// standby. Each wheel has its own PWM input. Only the selected channel is pulsed.
constexpr uint8_t DIR1 = 33, DIR2 = 26, STBY = 21;
constexpr uint8_t MOTOR_PWM[] = {27, 19, 25}; // Physical wheels 1–3: D1-A, D2-A, D1-B.
constexpr int UART_RX = 7, UART_TX = 8;
constexpr uint16_t TICK_US = 125;                  // eight ticks per 1 kHz PWM cycle
constexpr uint16_t LEASE_TICKS = 100000 / TICK_US; // five missing 20 ms control frames
constexpr uint32_t STATUS_MS = 25;
// ENCODER SCALE (A2, Encoder). Convert a wheel angle to raw edge counts:
// counts = angle / 360 * gearbox-output turns per wheel turn
//          * gearbox ratio * decoded counts per motor-shaft turn.
// This encoder and gearbox have their own calibration, independent of the lab kit.
// Pololu #5229: 12 quadrature counts per motor-shaft turn, about 986.41:1 gearbox.
constexpr double GEAR_RATIO =
    (25.0 * 34 * 35 * 34 * 34 * 34 * 27) / (12.0 * 9 * 12 * 14 * 14 * 14 * 9);
constexpr double COUNTS_PER_OUTPUT_TURN = 12.0 * GEAR_RATIO;
// One encoder transition spends TICKS_PER_SECOND credits. The speed (counts per
// second) adds credits each timer tick, keeping the interrupt math integral.
constexpr int32_t TICKS_PER_SECOND = 1000000 / TICK_US;
static_assert(sizeof(MOTOR_PWM) / sizeof(MOTOR_PWM[0]) == Link::CANISTER_COUNT &&
              sizeof(CARTRIDGES) / sizeof(CARTRIDGES[0]) == Link::CANISTER_COUNT,
              "Each canister needs a driver channel and cartridge settings");
constexpr double wheelCountsPerDegree(uint8_t index) {
  return COUNTS_PER_OUTPUT_TURN * CARTRIDGES[index].gearboxOutputTurnsPerWheelTurn / 360.0;
}
// Scale the same angular speeds and travel allowances to each wheel's gearing.
// Keep the integer profiles in RAM for use by the timer and encoder interrupts.
struct PaceProfile {
  int32_t cruiseRate, approachRate, approachCounts;
  int32_t maxCredit, maxLead;
};
constexpr PaceProfile wheelPace(uint8_t index) {
  const double c = wheelCountsPerDegree(index);
  return {int32_t(c * LOCAL_CRUISE_DEG_PER_SEC + 0.5), int32_t(c * LOCAL_APPROACH_DEG_PER_SEC + 0.5),
          int32_t(c * LOCAL_APPROACH_DEGREES + 0.5),
          int32_t(c * 0.5 + 1) * TICKS_PER_SECOND, int32_t(c * 8 + 1) * TICKS_PER_SECOND};
}
DRAM_ATTR const PaceProfile localPace[Link::CANISTER_COUNT] = {wheelPace(0), wheelPace(1), wheelPace(2)};
constexpr double C1_COUNTS_PER_DEGREE = wheelCountsPerDegree(0);
constexpr int32_t EDGE_CREEP_RATE = int32_t(C1_COUNTS_PER_DEGREE * Link::EDGE_CREEP_DEG_PER_SEC + 0.5);
constexpr int32_t EDGE_GOAL_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * Link::EDGE_FORWARD_DEGREES + 0.5);
constexpr int32_t EDGE_BACKOFF_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * Link::EDGE_BACKOFF_DEGREES + 0.5);
constexpr int32_t EDGE_PROVE_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * EDGE_PROVE_MOTION_DEGREES + 0.5);
constexpr int32_t ROCK_TOLERANCE_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * ROCK_TOLERANCE_DEGREES + 0.5);
constexpr int32_t ROCK_CRUISE_RATE = int32_t(C1_COUNTS_PER_DEGREE * ROCK_CRUISE_DEG_PER_SEC + 0.5);
constexpr int32_t ROCK_APPROACH_RATE = int32_t(C1_COUNTS_PER_DEGREE * ROCK_APPROACH_DEG_PER_SEC + 0.5);
constexpr int32_t ROCK_APPROACH_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * ROCK_APPROACH_DEGREES + 0.5);
constexpr int32_t BENCH_ROCK_APPROACH_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * BENCH_ROCK_APPROACH_DEGREES + 0.5);
constexpr int32_t ROCK2_RAMP_RATE = int32_t(C1_COUNTS_PER_DEGREE * ROCK2_RAMP_TARGET_DEG_PER_SEC + 0.5);
constexpr int32_t ROCK2_APPROACH_COUNTS = int32_t(C1_COUNTS_PER_DEGREE * ROCK2_APPROACH_DEGREES + 0.5);
constexpr int32_t ROCK_RAMP_TICKS = ROCK_RAMP_MS * 1000 / TICK_US;
constexpr uint32_t C1_PATH_LIMIT = uint32_t(C1_COUNTS_PER_DEGREE * Link::MAX_PATH_DEGREES);
static_assert(EDGE_CREEP_RATE > 0 && EDGE_CREEP_RATE < TICKS_PER_SECOND && EDGE_PROVE_COUNTS > 0 &&
              EDGE_GOAL_COUNTS + 2 * EDGE_BACKOFF_COUNTS < C1_PATH_LIMIT, "Review EDGE travel settings");
// A reversal may add outward coast and return travel. Allow 2 degrees per leg in this bench job.
constexpr uint32_t benchRockPathLimit(uint8_t command) {
  return uint32_t(C1_COUNTS_PER_DEGREE * (Link::benchRockTravelDegrees(command) + 2 * Link::BENCH_ROCK_LEGS));
}
static_assert(ROCK_CRUISE_RATE < TICKS_PER_SECOND && ROCK2_RAMP_RATE < TICKS_PER_SECOND &&
              ROCK_APPROACH_COUNTS > ROCK_TOLERANCE_COUNTS && ROCK_TOLERANCE_COUNTS > 0,
              "Review the rock settings for this encoder");
// Allow at most half a degree of catch-up if the wheel sticks, and remember up
// to eight degrees of coasting ahead, during which PWM stays low.
constexpr bool validPace(uint8_t index) {
  const PaceProfile p = wheelPace(index);
  return !CARTRIDGES[index].enabled ||
         (p.approachRate > 0 && p.cruiseRate < TICKS_PER_SECOND && p.approachCounts > 0);
}
constexpr int32_t EDGE_MIN_DRIVE_CREDIT = EDGE_MIN_LAG_COUNTS * TICKS_PER_SECOND;
static_assert(EDGE_MIN_DRIVE_CREDIT > 0 && EDGE_MIN_DRIVE_CREDIT < wheelPace(0).maxCredit &&
              EDGE_CREEP_RATE * EDGE_WINDOW_MS * EDGE_MIN_SPEED_PERCENT >
                  EDGE_STOPPED_COUNTS * 100000, "Check EDGE thresholds against encoder resolution");
static_assert(validPace(0) && validPace(1) && validPace(2),
              "Review local encoder resolution and requested wheel speeds");

// MOTOR STATE MACHINE (A8). loop() dispatches on this phase. A finite move enters
// ADVANCING, then DONE after settling. SPINNING is a separate bench operation.
// A stop returns to IDLE. A fault disables drive and can latch an inspection lock.
enum Phase : uint8_t { IDLE = 0, ADVANCING = 1, SPINNING = 2, DONE = 3, FAULT = 4 };
enum RockLeg : uint8_t { NO_ROCK, ROCK_BACK, ROCK_RETURN };
enum Fault : uint8_t {
  NONE = 0,
  STALL = 1,
  SETUP_REQUIRED = 2,
  LINK_LOST = 4,
  OVERRUN = 5,
  ABORTED = 6,
  ENCODER = 7,
  TIMED_OUT = 8
};
// Diagnostic observations since the most recent drive leg began. Count changes
// on either line even if both changed before the ISR sampled the inputs.
struct EncoderActivity {
  uint32_t aChanges, bChanges, invalidBoth;
};
struct Encoder {
  uint8_t a, b, last;
  volatile uint32_t raw;
  EncoderActivity activity;
};
// EXTERNAL INTERRUPT INPUTS (A2/A7). Each entry lists GPIO A, GPIO B, last A/B
// state and count. Motor 1 uses A=34 and B=32 on the USB-C Feather.
// All three feedback channels are wired directly to this motor Feather.
Encoder local[Link::CANISTER_COUNT] = {{34, 32, 0, 0}, {39, 22, 0, 0}, {36, 20, 0, 0}};
// Motor USB command LASTFAULT recalls the most recent local motion fault after
// the screen sends STOP. This record is cleared by a reboot. Its fields never
// participate in control decisions.
struct DriveEvidence {
  uint32_t job, startedAt, startRaw;
  uint8_t wheel, attempt;
  bool finite;
  int32_t targetDelta;
};
DriveEvidence observedDrive{};
struct EncoderFaultReport {
  Fault reason;
  DriveEvidence drive;
  uint32_t elapsedMs;
  int32_t signedTravel;
  EncoderActivity channels[Link::CANISTER_COUNT];
} lastEncoderFault{};
// Quadrature transition table. Index = previous two bits followed by current
// two bits. Valid one-bit transitions add +1 or -1. No change and two-bit
// jumps add zero. CHANGE on both inputs captures all four edges of a cycle.
DRAM_ATTR const int8_t quad[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
struct Reference {
  bool known = false, inspection = false;
  uint32_t lastGoal = 0;
  double fraction = 0; // fractional encoder count carried into the next job
} reference[Link::CANISTER_COUNT];

Link::Status status{};
uint8_t wheel = 0, quantity = 0; // wheel is 1–3 while servicing a job
uint8_t activeCommand = 0;       // for NUDGE, quantity is the active attempt number
uint32_t nudgeDoneAt = 0, demoPieceStarted = 0;
// This independent timer keeps ticking through stops and dwell between tries.
// It is refreshed only when a different piece job starts, never by a heartbeat.
volatile uint32_t demoTicksLeft = 0;
volatile bool demoCutoff = false;
constexpr uint32_t DEMO_TICKS = Link::DEMO_PIECE_TIMEOUT_MS * (1000UL / TICK_US);
static_assert(1000UL % TICK_US == 0 && DEMO_TICKS > LEASE_TICKS, "Check demo watchdog period");
uint32_t edgeLegStarted = 0, edgeWindowAt = 0;
int32_t edgeWindowTravel = 0;
uint32_t previousEdgeWindowMs = 0;
int32_t previousEdgeCounts = 0;
bool edgeStoppingForBackoff = false;
bool handshake = false, timerReady = false, settling = false;
uint32_t highestJob = 0, jobStarted = 0, lastProgress = 0, stoppedAt = 0, lastStatus = 0;
int32_t lastTravel = 0, progressMark = 0;
uint32_t spinProgressRaw = 0;
// A pocket-indexing command can request several pieces from one canister.
constexpr uint8_t MAX_STEP_POCKETS = 6;
int32_t pocketMark[MAX_STEP_POCKETS] = {}, tolerance = 0;
double nextFraction = 0;
int32_t settledTravel = 0;
uint32_t settledPath = 0;
// SHARED DATA (A7). Encoder edges, timer ticks and foreground services access
// the same drive state. Critical sections protect multi-field updates. volatile
// alone would not make a read/update sequence atomic.
portMUX_TYPE ioLock = portMUX_INITIALIZER_UNLOCKED;
volatile bool armed = false, reached = false, expired = false;
volatile uint16_t lease = 0;
volatile uint8_t feedbackChannel = Link::CANISTER_COUNT, pwmStep = 0, duty = 0;
volatile bool stopOnEncoderTarget = false;
volatile int8_t sign = 1;
volatile int32_t targetTravel = 0;
volatile uint32_t origin = 0, selectedMask = 0, appliedMask = 0;
volatile bool paceEnabled = false;
volatile int32_t paceCredit = 0;
// For paced forward moves, advance this clock only while the controller requests
// torque. All eight PWM slots count at any nonzero duty, even the low slots.
volatile uint32_t driveDemandTicks = 0;
uint32_t demandAtProgress = 0;
constexpr uint32_t STALL_DEMAND_TICKS = NO_PROGRESS_MS * (1000UL / TICK_US);
volatile RockLeg rockLeg = NO_ROCK;
volatile uint16_t rampTicks = 0;
volatile int32_t rockApproachCounts = ROCK_APPROACH_COUNTS;
volatile bool fullSpeedRock = false;
volatile bool edgeCreep = false;
uint8_t benchRockLegIndex = 0;
// The local encoder ISR counts each valid edge in either direction, including
// backlash, coast and the two-second observation period between attempts.
volatile bool measurePath = false, pathTripped = false;
volatile uint32_t pathCounts = 0;
volatile uint32_t pathLimit = C1_PATH_LIMIT;

// GPIO helpers used by interrupt handlers. Read or set the appropriate register
// for the pin bank. All functions ending in Locked expect ioLock to be held.
static inline __attribute__((always_inline)) bool readPin(uint8_t pin) {
  return pin < 32 ? ((GPIO.in >> pin) & 1U) : ((GPIO.in1.val >> (pin - 32)) & 1U);
}

static inline __attribute__((always_inline)) void low(uint8_t pin) {
  if (pin < 32)
    GPIO.out_w1tc = uint32_t(1) << pin;
  else
    GPIO.out1_w1tc.val = uint32_t(1) << (pin - 32);
}

static inline __attribute__((always_inline)) void high(uint8_t pin) {
  if (pin < 32)
    GPIO.out_w1ts = uint32_t(1) << pin;
  else
    GPIO.out1_w1ts.val = uint32_t(1) << (pin - 32);
}

// MOTOR MEASUREMENT. Resolve unsigned encoder wrap and the installed encoder
// sign into signed travel relative to the saved start position.
static inline __attribute__((always_inline)) int32_t forwardTravel(uint32_t raw) {
  // Subtraction in uint32_t also works when an encoder counter wraps through zero.
  return int32_t(sign > 0 ? raw - origin : origin - raw);
}

// ACTUATION. Clear the old PWM output, then set the selected output(s).
// Passing zero removes drive from the PWM pins.
static inline __attribute__((always_inline)) void applyPwmLocked(uint32_t mask) {
  if (appliedMask == mask)
    return;
  GPIO.out_w1tc = appliedMask;
  GPIO.out_w1ts = mask;
  appliedMask = mask;
}

static inline __attribute__((always_inline)) void offLocked() {
  low(STBY);
  applyPwmLocked(0);
  low(DIR1);
  low(DIR2);
  duty = 0;
  selectedMask = 0;
  paceEnabled = false;
}

// POSITION CUTOFF. A local encoder edge can cut drive at the target before the
// next pass through loop(). Rock strokes briefly use the driver's short brake.
static inline __attribute__((always_inline)) void stopAtTargetLocked(uint32_t raw) {
  const int32_t travel = forwardTravel(raw);
  if (armed && !expired && !pathTripped && !reached &&
      (rockLeg == ROCK_BACK ? travel <= targetTravel : travel >= targetTravel)) {
    if (rockLeg == NO_ROCK) {
      offLocked();
    } else {
      // TB6612 short brake: keep the selected direction and STBY high with PWM low.
      applyPwmLocked(0);
      selectedMask = 0;
      duty = 0;
      paceEnabled = false;
    }
    reached = true;
  }
}

// EXTERNAL INTERRUPT / EVENT CHECKER: record a real A/B transition on motors 1–3.
void IRAM_ATTR onEncoder(void *arg) {
  Encoder &e = *static_cast<Encoder *>(arg);
  portENTER_CRITICAL_ISR(&ioLock);
  const uint8_t ab = (uint8_t(readPin(e.a)) << 1) | uint8_t(readPin(e.b));
  const uint8_t changed = ab ^ e.last;
  e.activity.aChanges += (changed >> 1);
  e.activity.bChanges += (changed & 1U);
  e.activity.invalidBoth += (changed == 3);
  const int8_t step = quad[(e.last << 2) | ab];
  e.raw += step;
  e.last = ab;
  const uint8_t channel = feedbackChannel;
  if (channel < Link::CANISTER_COUNT && &e == &local[channel]) {
    if (paceEnabled) {
      const PaceProfile &p = localPace[channel];
      const int32_t signedStep = rockLeg == ROCK_BACK ? -step : step;
      const int32_t credit = paceCredit - signedStep * sign * TICKS_PER_SECOND;
      paceCredit = credit < -p.maxLead ? -p.maxLead : (credit > p.maxCredit ? p.maxCredit : credit);
    }
    if (stopOnEncoderTarget)
      stopAtTargetLocked(e.raw);
    // Continue counting coast and direction changes after cutoff and between attempts.
    if (measurePath && step) {
      ++pathCounts;
      if (pathCounts > pathLimit || (pathCounts == pathLimit && !reached)) {
        pathTripped = true;
        offLocked();
      }
    }
  }
  portEXIT_CRITICAL_ISR(&ioLock);
}

// FEEDBACK CONTROL (A5 / A6 comparison). One timer tick adds the desired rate
// to paceCredit. Each actual forward encoder count subtracts TICKS_PER_SECOND.
// Positive credit means measured motion is behind the commanded trajectory.
// The controller then enables PWM slots up to the configured duty ceiling.
// This is on/off feedback on accumulated travel lag. It has no proportional
// and integral gain terms, so it does not implement the course's PI law.
// Manual ROCK2 deliberately permits full duty in the middle of a stroke.
// TIMER INTERRUPT: pace the selected local wheel with its encoder, generate PWM and supervise the link.
void IRAM_ATTR onTimer() {
  portENTER_CRITICAL_ISR(&ioLock);
  if (demoTicksLeft && --demoTicksLeft == 0 && armed && !reached) {
    demoCutoff = true;
    offLocked();
  }
  if (armed && lease && --lease == 0) {
    expired = true;
    offLocked();
  }
  // 125 microseconds per slot and eight slots per period give 1 kHz PWM.
  // Compare the slot number with duty (0-8). The pace gate can skip a slot.
  pwmStep = (pwmStep + 1) & 7;
  bool fullCruise = false;
  if (paceEnabled) {
    const uint8_t channel = feedbackChannel;
    const PaceProfile &p = localPace[channel];
    const int32_t travel = forwardTravel(local[channel].raw);
    int32_t rate;
    if (rockLeg == NO_ROCK) {
      rate = targetTravel > 0 && travel >= targetTravel - p.approachCounts ? p.approachRate : p.cruiseRate;
    } else if (edgeCreep) {
      rate = EDGE_CREEP_RATE;
    } else {
      const int32_t remaining = rockLeg == ROCK_BACK ? travel - targetTravel : targetTravel - travel;
      if (rampTicks < ROCK_RAMP_TICKS) ++rampTicks;
      const int32_t cruiseRate = fullSpeedRock ? ROCK2_RAMP_RATE : ROCK_CRUISE_RATE;
      const bool approaching = remaining <= rockApproachCounts;
      fullCruise = fullSpeedRock && !approaching && rampTicks == ROCK_RAMP_TICKS;
      rate = approaching ? ROCK_APPROACH_RATE :
             ROCK_APPROACH_RATE + (cruiseRate - ROCK_APPROACH_RATE) * rampTicks / ROCK_RAMP_TICKS;
    }
    const int32_t credit = paceCredit + rate;
    paceCredit = credit > p.maxCredit ? p.maxCredit : credit;
  }
  const bool driveRequested = duty && selectedMask && (!paceEnabled || fullCruise || paceCredit > 0);
  if (driveRequested)
    ++driveDemandTicks;
  applyPwmLocked(driveRequested && pwmStep < duty ? selectedMask : 0);
  portEXIT_CRITICAL_ISR(&ioLock);
}

// MEASUREMENT SERVICE. Snapshot the selected encoder under the interrupt lock.
uint32_t readEncoder(uint8_t index) {
  portENTER_CRITICAL(&ioLock);
  const uint32_t raw = local[index].raw;
  portEXIT_CRITICAL(&ioLock);
  return raw;
}

// CONFIGURATION CHECKER. Reject absent or invalid cartridges before accepting
// motion. configuredMask() also masks wheels that require physical inspection.
bool settingsValid(uint8_t i) {
  const Cartridge &w = CARTRIDGES[i];
  if (!w.enabled || !w.pocketsPerTurn || (w.forwardSign != 1 && w.forwardSign != -1))
    return false;
  const double pitch =
      COUNTS_PER_OUTPUT_TURN * w.gearboxOutputTurnsPerWheelTurn / w.pocketsPerTurn;
  return pitch >= 32 &&
         pitch <= 10000000; // guarantees enough resolution and bounded integer targets
}

uint8_t configuredMask() {
  uint8_t bits = 0;
  for (uint8_t i = 0; i < Link::CANISTER_COUNT; i++)
    if (settingsValid(i) && !reference[i].inspection)
      bits |= 1U << i;
  return bits;
}

// SERVICE: stop the bridge, latch the reason and prevent an automatic retry of partial travel.
void fault(Fault why) {
  portENTER_CRITICAL(&ioLock);
  offLocked();
  if (status.phase != FAULT && observedDrive.wheel && observedDrive.wheel == wheel &&
      observedDrive.job == status.job && (why == STALL || why == ENCODER || why == OVERRUN)) {
    lastEncoderFault.reason = why;
    lastEncoderFault.drive = observedDrive;
    lastEncoderFault.elapsedMs = millis() - observedDrive.startedAt;
    const uint32_t raw = local[wheel - 1].raw;
    lastEncoderFault.signedTravel = int32_t(sign > 0 ? raw - observedDrive.startRaw : observedDrive.startRaw - raw);
    for (uint8_t i = 0; i < Link::CANISTER_COUNT; ++i)
      lastEncoderFault.channels[i] = local[i].activity;
  }
  armed = false;
  lease = 0;
  demoTicksLeft = 0;
  demoCutoff = false;
  measurePath = false;
  portEXIT_CRITICAL(&ioLock);
  if (wheel && (status.phase == ADVANCING || status.phase == SPINNING || why == OVERRUN || why == ENCODER))
    reference[wheel - 1].inspection = true;
  if (status.phase != FAULT) {
    status.phase = FAULT;
    status.fault = why;
  }
}

// SERVICE: accept STOP. A partial job requires inspection and re-indexing before restarting.
void enterIdle(uint32_t job) {
  if (wheel && status.phase == ADVANCING)
    reference[wheel - 1].inspection = true;
  portENTER_CRITICAL(&ioLock);
  offLocked();
  armed = false;
  reached = false;
  expired = false;
  demoTicksLeft = 0;
  demoCutoff = false;
  measurePath = false;
  pathTripped = false;
  rockLeg = NO_ROCK;
  lease = 0;
  feedbackChannel = Link::CANISTER_COUNT;
  stopOnEncoderTarget = false;
  observedDrive.wheel = 0;
  portEXIT_CRITICAL(&ioLock);
  settling = false;
  wheel = 0;
  quantity = 0;
  activeCommand = 0;
  status.job = job;
  status.phase = IDLE;
  status.fault = NONE;
  status.indexed = 0;
  status.encoder = 0;
}

// ACTUATOR SERVICE. Begin with the bridge off, verify travel budget, set
// direction, select exactly one PWM channel, then release driver standby.
// The timer generates the individual pulses after this foreground call.
// The continuous SPIN test uses speed feedback without a position target.
void startDrive(uint8_t i, uint8_t speed, int32_t goal, RockLeg leg = NO_ROCK) {
  portENTER_CRITICAL(&ioLock);
  if (activeCommand == Link::DEMO_NUDGE && (demoCutoff || !demoTicksLeft)) {
    demoCutoff = true;
    offLocked();
    portEXIT_CRITICAL(&ioLock);
    return;
  }
  if ((armed && expired) || pathTripped) {
    portEXIT_CRITICAL(&ioLock);
    return; // retain the hardware cutoff until the foreground reports LINK_LOST
  }
  offLocked();
  if (measurePath) {
    const int32_t travel = forwardTravel(local[i].raw);
    const uint32_t remaining = uint32_t(goal > travel ? goal - travel : travel - goal);
    if (pathCounts >= pathLimit || remaining > pathLimit - pathCounts) {
      pathTripped = true;
      portEXIT_CRITICAL(&ioLock);
      return; // there is insufficient measured travel left for this leg
    }
  }
  targetTravel = goal;
  feedbackChannel = i;
  stopOnEncoderTarget = status.phase != SPINNING;
  const uint32_t raw = local[i].raw;
  observedDrive = {status.job, millis(), raw, wheel, quantity, stopOnEncoderTarget,
                   stopOnEncoderTarget ? goal - forwardTravel(raw) : 0};
  for (Encoder &e : local)
    e.activity = {};
  rockLeg = leg;
  edgeCreep = activeCommand == Link::EDGE;
  fullSpeedRock = activeCommand == Link::ROCK2;
  rockApproachCounts = activeCommand == Link::ROCK ? BENCH_ROCK_APPROACH_COUNTS : ROCK_APPROACH_COUNTS;
  if (fullSpeedRock)
    rockApproachCounts = ROCK2_APPROACH_COUNTS;
  rampTicks = 0;
  armed = true;
  reached = false;
  expired = false;
  lease = LEASE_TICKS;
  if (leg == ROCK_BACK) high(DIR2);
  else high(DIR1);
  selectedMask = uint32_t(1) << MOTOR_PWM[i];
  paceEnabled = true;
  paceCredit = 0;
  demandAtProgress = driveDemandTicks;
  pwmStep = 7; // start on the first pulse of a fresh PWM cycle
  duty = speed;
  high(STBY);
  portEXIT_CRITICAL(&ioLock);
}

// Establish the mechanical forward coordinate and start a fresh piece travel budget.
void beginNudgeOrigin(uint8_t i) {
  uint32_t firstLimit = C1_PATH_LIMIT;  // non-optical JOG and EDGE are on wheel 1
  if (Link::isBenchRock(activeCommand))
    firstLimit = benchRockPathLimit(activeCommand);
  if (Link::isOptical(activeCommand))
    firstLimit = uint32_t(ceil(wheelCountsPerDegree(i) * (Link::dispenseStepDegrees(wheel) + NUDGE_TOLERANCE_DEGREES)));
  portENTER_CRITICAL(&ioLock);
  feedbackChannel = i;
  origin = local[i].raw;
  sign = CARTRIDGES[i].forwardSign;
  measurePath = true;
  pathLimit = firstLimit;
  pathCounts = 0;
  pathTripped = false;
  portEXIT_CRITICAL(&ioLock);
  reference[i].known = false;
}

// Every endpoint is relative to the same encoder origin, so coast cannot accumulate between legs.
void startRockLeg(RockLeg leg, int32_t goal, uint32_t now) {
  const int32_t travel = forwardTravel(readEncoder(0));
  lastTravel = progressMark = leg == ROCK_BACK ? -travel : travel;
  tolerance = ROCK_TOLERANCE_COUNTS;
  settling = false;
  lastProgress = now;
  status.phase = ADVANCING;
  const uint8_t rockDuty = activeCommand == Link::ROCK2 ? 8 : ROCK_MAX_DUTY;
  startDrive(0, rockDuty, goal, leg);
}

// BENCH SERVICE. Select the next absolute endpoint from the manual rock pattern.
// Reverse and return strokes share the encoder origin of the first stroke.
void startBenchRockLeg(uint32_t now) {
  const double goalDegrees = Link::benchRockTargetDegrees(activeCommand, benchRockLegIndex);
  const double previousDegrees = benchRockLegIndex ? Link::benchRockTargetDegrees(activeCommand, benchRockLegIndex - 1) : 0;
  const RockLeg direction = goalDegrees < previousDegrees ? ROCK_BACK : ROCK_RETURN;
  startRockLeg(direction, int32_t(lround(C1_COUNTS_PER_DEGREE * goalDegrees)), now);
}

// COMMISSIONING SERVICE. Start one slow edge-test leg with a fresh window for
// measuring slowdown. Normal beam-based dispensing uses startSingleStep().
void startEdgeLeg(RockLeg direction, int32_t goal, uint32_t now) {
  const int32_t forward = forwardTravel(readEncoder(0));
  lastTravel = progressMark = direction == ROCK_BACK ? -forward : forward;
  edgeLegStarted = edgeWindowAt = lastProgress = now;
  edgeWindowTravel = lastTravel;
  previousEdgeWindowMs = 0;
  previousEdgeCounts = 0;
  edgeStoppingForBackoff = false;
  settling = false;
  tolerance = ROCK_TOLERANCE_COUNTS;
  status.phase = ADVANCING;
  startDrive(0, LOCAL_MAX_DUTY, goal, direction);
}

// JAM CHECK AND RESPONSE (EDGE test only). Compare directed encoder progress
// with the commanded creep rate while the drive is behind. A bind can trigger
// braking and one bounded backoff, or a latched stall fault. Encoder counts
// measure the motor shaft, so a slipping coupler can conceal a jam at the wheel.
// This window measures net progress in the driven direction. Jitter alone cannot satisfy it.
void checkEdgeSlowdown(int32_t travel, uint32_t now) {
  if (now - edgeLegStarted < EDGE_STARTUP_MS) {
    edgeWindowTravel = travel;
    edgeWindowAt = now;
    return;
  }
  const uint32_t elapsed = now - edgeWindowAt;
  if (elapsed < EDGE_WINDOW_MS || now - edgeLegStarted < EDGE_STARTUP_MS + EDGE_WINDOW_MS)
    return;
  const int32_t progress = travel - edgeWindowTravel;
  edgeWindowTravel = travel;
  edgeWindowAt = now;
  // A free-running disk can coast ahead of the requested angle. The speed controller
  // deliberately cuts PWM then, so reset the slowdown history while it is on schedule.
  const bool behind = paceCredit >= EDGE_MIN_DRIVE_CREDIT;
  const int32_t minRate = EDGE_CREEP_RATE * EDGE_MIN_SPEED_PERCENT;
  const bool hardlyMoving = progress <= EDGE_STOPPED_COUNTS;
  const bool sustainedSlow = previousEdgeWindowMs && int64_t(progress) * 100000 < minRate * int64_t(elapsed) &&
      (int64_t(previousEdgeCounts) + progress) * 100000 <
          int64_t(minRate) * (previousEdgeWindowMs + elapsed);
  previousEdgeWindowMs = behind ? elapsed : 0;
  previousEdgeCounts = progress;
  if (!behind || (!hardlyMoving && !sustainedSlow))
    return;
  bool stalled = false;
  bool tripped = false;
  portENTER_CRITICAL(&ioLock);
  if (armed && !expired && !pathTripped && !reached && paceCredit >= EDGE_MIN_DRIVE_CREDIT) {
    tripped = true;
    stalled = rockLeg == ROCK_BACK || quantity == 2 || travel < EDGE_PROVE_COUNTS;
    if (stalled) {
      offLocked();
    } else {
      targetTravel = forwardTravel(local[0].raw);
      stopAtTargetLocked(local[0].raw);
      edgeStoppingForBackoff = true;
      status.indexed = Link::EDGE_BIND_DETECTED;
    }
  }
  portEXIT_CRITICAL(&ioLock);
  if (stalled)
    fault(STALL);
  if (tripped)
    Serial.printf("EDGE %s: %ld net counts in %lu ms; %s\n", hardlyMoving ? "stopped" : "slow",
                  (long)progress, (unsigned long)elapsed, stalled ? "drive off" : "braking before backoff");
}

// SERVICE: target the next angle relative to the original piece position. Retrying
// keeps the traveled-path counter, so coast and reversals cannot enlarge the budget.
void startSingleStep(uint32_t now) {
  const uint8_t i = wheel - 1;
  const double countsPerDegree = wheelCountsPerDegree(i);
  const bool demo = activeCommand == Link::DEMO_NUDGE;
  const bool optical = Link::isOptical(activeCommand);
  // Every optical target is relative to the start of the piece. Repeated frames
  // for an existing attempt cannot add motion.
  const unsigned stepDegrees = Link::dispenseStepDegrees(wheel);
  const unsigned degrees = demo ? unsigned(quantity) * stepDegrees :
                           optical ? Link::forwardTargetDegrees(wheel, quantity) : Link::NUDGE_DEGREES;
  if (countsPerDegree * (degrees + NUDGE_TOLERANCE_DEGREES) >= INT32_MAX / 2) {
    fault(ENCODER); return;
  }
  if (!optical || quantity == 1)
    beginNudgeOrigin(i);
  else {
    const double expected = degrees + NUDGE_TOLERANCE_DEGREES;
    const unsigned maximum = demo ? unsigned(Link::MAX_DEMO_ATTEMPTS) * stepDegrees :
                                    Link::MAX_PATH_DEGREES;
    const double limitDegrees = fmin(double(maximum), expected);
    const uint32_t cumulativeLimit = uint32_t(ceil(countsPerDegree * limitDegrees));
    const uint32_t stepAllowance = uint32_t(ceil(countsPerDegree *
                                                (stepDegrees + NUDGE_TOLERANCE_DEGREES)));
    portENTER_CRITICAL(&ioLock);
    const uint32_t oneMoveLimit = pathCounts + stepAllowance;
    pathLimit = demo && oneMoveLimit < cumulativeLimit ? oneMoveLimit : cumulativeLimit;
    portEXIT_CRITICAL(&ioLock);
  }
  const int32_t travel = forwardTravel(readEncoder(i));
  jobStarted = now;
  const int32_t goal = int32_t(lround(countsPerDegree * degrees));
  tolerance = int32_t(ceil(countsPerDegree * NUDGE_TOLERANCE_DEGREES));
  lastTravel = progressMark = travel;
  lastProgress = now;
  settling = false;
  status.phase = ADVANCING;
  startDrive(i, LOCAL_MAX_DUTY, goal);
}

// SERVICE: validate a new job before the selected wheel receives power.
void startJob(const Link::Control &c, uint32_t now) {
  highestJob = c.job;
  status.job = c.job;
  status.indexed = 0;
  status.fault = NONE;
  if (!timerReady) {
    fault(TIMED_OUT);
    return;
  }
  const bool spin = c.command == 3;
  const bool nudge = Link::isOptical(c.command);
  const bool rock = Link::isBenchRock(c.command);
  const bool jog = c.command == Link::JOG;
  const bool step = c.command == 1;
  if (!Link::validCanister(c.wheel) || (spin && (c.wheel != 1 || c.qty != 0)) ||
      ((rock || jog || c.command == Link::EDGE) && (c.wheel != 1 || c.qty != 1)) || (nudge && c.qty != 1) ||
      (step && (c.qty < 1 || c.qty > MAX_STEP_POCKETS || (c.wheel == 1 && c.qty != 1)))) {
    fault(ABORTED);
    return;
  }
  wheel = c.wheel;
  quantity = c.qty;
  activeCommand = c.command;
  const uint8_t i = wheel - 1;
  if (!(configuredMask() & (1U << i))) {
    fault(SETUP_REQUIRED);
    return;
  }
  if (nudge || jog) {
    if (c.command == Link::DEMO_NUDGE) {
      demoPieceStarted = now;
      portENTER_CRITICAL(&ioLock);
      demoTicksLeft = DEMO_TICKS;
      demoCutoff = false;
      portEXIT_CRITICAL(&ioLock);
    }
    startSingleStep(now);
    return;
  }
  if (activeCommand == Link::EDGE) {
    beginNudgeOrigin(0);
    jobStarted = now;
    startEdgeLeg(ROCK_RETURN, EDGE_GOAL_COUNTS, now);
    return;
  }
  if (rock) {
    beginNudgeOrigin(0);
    benchRockLegIndex = 0;
    jobStarted = now;
    startBenchRockLeg(now);
    return;
  }
  const Cartridge &w = CARTRIDGES[i];
  Reference &ref = reference[i];
  const uint32_t actual = readEncoder(i);
  if (spin) {
    ref.known = false;  // An unindexed stop establishes no physical pocket alignment.
    spinProgressRaw = actual;
    sign = w.forwardSign;
    lastProgress = now;
    status.phase = SPINNING;
    startDrive(i, LOCAL_MAX_DUTY, 0);
    return;
  }
  if (!ref.known) {
    ref.lastGoal = actual;
    ref.fraction = 0;
    ref.known = true;
  }
  // C1's empty-wheel STEP spans 60 degrees, independent of its three physical
  // pockets. Other wheels still index by pocket. Carry previous coast and rounding.
  const double pitch = i == 0 ? C1_COUNTS_PER_DEGREE * Link::STEP_DEGREES :
                                COUNTS_PER_OUTPUT_TURN * w.gearboxOutputTurnsPerWheelTurn / w.pocketsPerTurn;
  for (uint8_t n = 0; n < quantity; n++)
    pocketMark[n] = int32_t(lround(pitch * (n + 1) + ref.fraction));
  nextFraction = pitch * quantity + ref.fraction - pocketMark[quantity - 1];
  tolerance = int32_t(ceil(pitch * MAX_OVERSHOOT_POCKETS));
  sign = w.forwardSign;
  origin = ref.lastGoal;
  lastTravel = forwardTravel(actual);
  progressMark = lastTravel;
  if (lastTravel < -tolerance || lastTravel > tolerance) {
    fault(OVERRUN);
    return;
  }
  jobStarted = now;
  lastProgress = now;
  settling = false;
  status.phase = ADVANCING;
  startDrive(i, LOCAL_MAX_DUTY, pocketMark[quantity - 1]);
}

void servicePositionState(uint32_t now);

// LINK WATCHDOG. Valid matching control packets refresh a short drive timeout.
void renewDriveLease() {
  portENTER_CRITICAL(&ioLock);
  if (armed && !expired)
    lease = LEASE_TICKS;
  portEXIT_CRITICAL(&ioLock);
}

// EVENT CHECKER / DISPATCH: validate the session, job identity and selected canister.
void control(const Link::Control &c, uint32_t now) {
  if (!c.session)
    return;
  if (c.session != status.session) {
    enterIdle(c.job);
    highestJob = 0;
    handshake = false;
    status.session = c.session;
  }
  if (c.command == 0 || c.command == 2) {
    enterIdle(c.job);
    handshake = (c.command == 0);
    return;
  }
  if ((c.command != 1 && c.command != 3 && !Link::isOptical(c.command) &&
       !Link::isBenchRock(c.command) && c.command != Link::JOG && c.command != Link::EDGE) ||
      !handshake || !c.job) {
    if (c.job > highestJob)
      highestJob = c.job;
    if (!wheel)
      status.job = c.job;
    fault(ABORTED);
    return;
  }
  if (status.phase == IDLE) {
    if (c.job > highestJob)
      startJob(c, now);
    return;
  }
  if (activeCommand == Link::EDGE && c.command == Link::EDGE) {
    if (c.job < status.job || (c.job == status.job && c.qty == 1 && quantity == 2))
      return;
    if (c.job == status.job && c.wheel == wheel && quantity == 1 && c.qty == 2 &&
        status.phase == DONE && status.indexed == Link::EDGE_BACKED_OFF) {
      servicePositionState(now); // Check stopped position, remaining travel, and the original drive lease.
      if (status.phase != DONE)
        return;
      if (now - nudgeDoneAt < Link::NUDGE_WAIT_MS) {
        renewDriveLease();
        return;
      }
      quantity = 2;
      startEdgeLeg(ROCK_RETURN, EDGE_GOAL_COUNTS, now);
      return;
    }
  }
  // EVENT CHECKER: only the immediate next attempt for the same piece, or
  // attempt one of the next piece, may restart after the stopped observation window.
  if (Link::isOptical(activeCommand) && c.command == activeCommand) {
    if (c.job < status.job || (c.job == status.job && c.wheel == wheel && c.qty > 0 && c.qty < quantity))
      return;
    const bool nextAttempt = c.job == status.job && c.qty == quantity + 1 &&
                             c.qty <= (activeCommand == Link::DEMO_NUDGE ? Link::MAX_DEMO_ATTEMPTS : Link::maxAttempts(wheel));
    const bool nextPiece = c.job > highestJob && c.job - highestJob == 1 && c.qty == 1;
    if (status.phase == DONE && c.wheel == wheel && (nextAttempt || nextPiece)) {
      servicePositionState(now);
      if (status.phase != DONE)
        return;
      if (now - nudgeDoneAt < Link::NUDGE_WAIT_MS) {
        renewDriveLease();
        return;
      }
      if (nextAttempt) {
        if (activeCommand == Link::DEMO_NUDGE &&
            (uint32_t(now - demoPieceStarted) >= Link::DEMO_PIECE_TIMEOUT_MS || !demoTicksLeft)) {
          fault(TIMED_OUT);
          return;
        }
        quantity = c.qty; // indexed still identifies the previous settled attempt
        startSingleStep(now);
      } else {
        startJob(c, now);
      }
      return;
    }
  }
  if (c.job != status.job || c.command != activeCommand ||
      (wheel && (wheel != c.wheel || quantity != c.qty))) {
    if (c.job > highestJob)
      highestJob = c.job;
    fault(ABORTED);
    handshake = false;
    return;
  }
  renewDriveLease();
}

// SPINNING services only the continuous bench command. Finite dispensing moves
// use ADVANCING and DONE below.
// SERVICE for the sustained-spin bench state.
void serviceSpinState(uint32_t now) {
  const uint32_t raw = readEncoder(0);
  status.encoder = int32_t(raw);
  const int32_t advance = int32_t(sign > 0 ? raw - spinProgressRaw : spinProgressRaw - raw);
  if (expired)
    fault(LINK_LOST);
  else if (advance < -64 || advance > 2500)
    fault(ENCODER);
  else if (advance >= 8) {
    spinProgressRaw = raw;
    lastProgress = now;
  } else if (now - lastProgress >= NO_PROGRESS_MS)
    fault(STALL);
}

// EVENT CHECKER. No writes to the motor or its state.
Fault checkTravelFault(bool linkExpired, bool budgetSpent, int32_t travel, bool rocking) {
  if (linkExpired) return LINK_LOST;
  if (budgetSpent) return OVERRUN;
  if (travel < progressMark - (rocking ? ROCK_TOLERANCE_COUNTS : 64) ||
      int64_t(travel) - lastTravel > 2500) return ENCODER;
  return NONE;
}

// SERVICE for ADVANCING and DONE. DONE still monitors coast, the stopped position and the drive lease.
void servicePositionState(uint32_t now) {
  // Capture the cutoff and position at the same instant, including coast.
  const uint8_t index = wheel - 1;
  portENTER_CRITICAL(&ioLock);
  const uint32_t raw = local[index].raw;
  stopAtTargetLocked(raw);
  const bool lost = expired, atTarget = reached, exhausted = pathTripped;
  const uint32_t measuredPath = pathCounts;
  const uint32_t demandNow = driveDemandTicks;
  portEXIT_CRITICAL(&ioLock);
  status.encoder = int32_t(raw);
  const bool reverse = rockLeg == ROCK_BACK;
  const bool rocking = rockLeg != NO_ROCK;
  const int32_t travel = reverse ? -forwardTravel(raw) : forwardTravel(raw);
  const int32_t goal = reverse ? -targetTravel : targetTravel;
  const Fault error = checkTravelFault(lost, exhausted, travel, rocking);
  if (error != NONE) {
    fault(error);
    return;
  }
  lastTravel = travel;
  const bool nudge = Link::isOptical(activeCommand);
  if (activeCommand == Link::DEMO_NUDGE && status.phase == ADVANCING &&
      (demoCutoff || !demoTicksLeft || uint32_t(now - demoPieceStarted) >= Link::DEMO_PIECE_TIMEOUT_MS)) {
    fault(TIMED_OUT);
    return;
  }
  if (activeCommand == 1) {
    while (status.indexed < quantity && travel >= pocketMark[status.indexed])
      ++status.indexed;
  }
  const bool edge = activeCommand == Link::EDGE;
  if (travel > goal + tolerance || ((edge || nudge) && status.phase == DONE && travel < goal - tolerance)) {
    fault(OVERRUN);
    return;
  }
  if (status.phase == DONE)
    return;
  if (now - jobStarted >= MAX_JOB_MS) {
    fault(TIMED_OUT);
    return;
  }
  // Reaching the target removes drive first. Only a quiet encoder interval
  // completes the move. Coast, excessive travel or a bad reading can still
  // prevent the transition to DONE.
  if (atTarget) {
    if (!settling) {
      settling = true;
      stoppedAt = now;
      settledTravel = travel;
      settledPath = measuredPath;
    }
    if (travel < goal - tolerance) {
      fault(ENCODER);
      return;
    }
    // Start the quiet interval again if the wheel coasts after the cutoff.
    if (travel != settledTravel || (rocking && measuredPath != settledPath)) {
      stoppedAt = now;
      settledTravel = travel;
      settledPath = measuredPath;
    }
    uint32_t quietTime = STOP_SETTLE_MS;
    if (edge && reverse)
      quietTime = Link::EDGE_QUIET_MS;
    if (now - stoppedAt >= quietTime) {
      if (edge && edgeStoppingForBackoff) {
        startEdgeLeg(ROCK_BACK, forwardTravel(readEncoder(0)) - EDGE_BACKOFF_COUNTS, now);
        return;
      }
      if (Link::isBenchRock(activeCommand) && benchRockLegIndex + 1 < Link::BENCH_ROCK_LEGS) {
        ++benchRockLegIndex;
        startBenchRockLeg(now);
        return;
      }
      if (rocking) {
        portENTER_CRITICAL(&ioLock);
        offLocked(); // release the short brake after the wheel is stationary
        portEXIT_CRITICAL(&ioLock);
      }
      if (nudge || edge) {
        nudgeDoneAt = now;
      } else if (activeCommand == 1) {
        Reference &ref = reference[wheel - 1];
        ref.lastGoal =
            sign > 0 ? origin + uint32_t(targetTravel) : origin - uint32_t(targetTravel);
        ref.fraction = nextFraction;
      }
      status.phase = DONE;
      status.indexed = edge ? (reverse ? Link::EDGE_BACKED_OFF : Link::EDGE_FINISHED) : quantity;
    }
    return;
  }
  if (travel - progressMark >= 8) {
    progressMark = travel;
    lastProgress = now;
    demandAtProgress = demandNow;
  }
  if (edge) {
    checkEdgeSlowdown(travel, now);
    return;
  }
  const bool stalled = rocking ? now - lastProgress >= ROCK_NO_PROGRESS_MS
                              : uint32_t(demandNow - demandAtProgress) >= STALL_DEMAND_TICKS;
  if (stalled)
    fault(STALL);
}

// INITIALIZATION (A2/A7). Bring every driver output low first. Attach a
// CHANGE interrupt to both encoder channels on each enabled local wheel.
// A 1 MHz hardware timer calls onTimer every 125 ticks (125 microseconds).
void begin() {
  low(STBY);
  pinMode(STBY, OUTPUT);
  for (uint8_t pin : {DIR1, DIR2}) {
    low(pin);
    pinMode(pin, OUTPUT);
  }
  for (uint8_t pin : MOTOR_PWM) {
    low(pin);
    pinMode(pin, OUTPUT);
  }
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, UART_RX, UART_TX);
  for (size_t i = 0; i < Link::CANISTER_COUNT; ++i) {
    if (!CARTRIDGES[i].enabled)
      continue; // Leave absent encoders disconnected during staged installation.
    Encoder &e = local[i];
    pinMode(e.a, INPUT);
    pinMode(e.b, INPUT);
    e.last = (uint8_t(readPin(e.a)) << 1) | uint8_t(readPin(e.b));
    attachInterruptArg(e.a, onEncoder, &e, CHANGE);
    attachInterruptArg(e.b, onEncoder, &e, CHANGE);
  }
  hw_timer_t *timer = timerBegin(1000000);
  if (timer) {
    timerAttachInterrupt(timer, onTimer);
    timerAlarm(timer, TICK_US, true, 0);
    timerReady = true;
  }
  Serial.printf("Motion controller. Enabled wheel mask 0x%02X. Motor timer %s.\n",
                configuredMask(), timerReady ? "ready" : "FAILED");
}

// EVENT CHECKER. Accept only a complete frame with the current protocol version and a valid CRC.
bool checkControlFrame(Link::Control &event) {
  return Link::receive(Serial2, event);
}

// Read-only bench command on USB-C, independent of the board-to-board UART.
// Requests are handled only after the motor stops; at most 16 bytes per pass.
void serviceUsbFaultQuery() {
  if (status.phase != IDLE && status.phase != FAULT) return;
  static constexpr char query[] = "LASTFAULT";
  static uint8_t matched = 0;
  for (uint8_t n = 0; n < 16 && Serial.available(); ++n) {
    int c = Serial.read();
    if (c != '\r' && c != '\n') {
      if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
      if (matched < sizeof(query) - 1 && c == query[matched]) ++matched;
      else matched = sizeof(query); // ignore the entire unrecognized line
      continue;
    }
    const bool requested = matched == sizeof(query) - 1;
    matched = 0;
    if (!requested) continue;
    const EncoderFaultReport &r = lastEncoderFault;
    if (!r.drive.wheel) {
      Serial.printf("LASTFAULT: no local motion fault recorded since restart.\n");
      return;
    }
    const char *name = r.reason == STALL ? "JAM" : r.reason == ENCODER ? "ENCODER" : "OVERRUN";
    Serial.printf("LASTFAULT wheel=%u fault=%s job=%lu attempt=%u ms=%lu travelCounts=%ld "
                  "targetDeltaCounts=%ld finite=%u\n", r.drive.wheel, name, (unsigned long)r.drive.job,
                  r.drive.attempt, (unsigned long)r.elapsedMs, (long)r.signedTravel,
                  (long)r.drive.targetDelta, unsigned(r.drive.finite));
    for (uint8_t i = 0; i < Link::CANISTER_COUNT; ++i) {
      const EncoderActivity &e = r.channels[i];
      Serial.printf("  M%u A=%lu B=%lu invalidBoth=%lu\n", i + 1, (unsigned long)e.aChanges,
                    (unsigned long)e.bChanges, (unsigned long)e.invalidBoth);
    }
    return;
  }
}

// COMMUNICATION SERVICE. Publish motor phase, fault, configuration and measured
// progress on change, plus a periodic heartbeat while nothing changes.
void serviceStatus(uint32_t now) {
  status.configuredMask = configuredMask();
  static uint8_t oldPhase = 255, oldFault = 255, oldCount = 255, oldMask = 255;
  if (oldPhase != status.phase || oldFault != status.fault || oldCount != status.indexed ||
      oldMask != status.configuredMask) {
    oldPhase = status.phase;
    oldFault = status.fault;
    oldCount = status.indexed;
    oldMask = status.configuredMask;
    Serial.printf("job=%lu wheel=%u phase=%u indexed=%u fault=%u enabled=0x%02X\n",
                  (unsigned long)status.job, wheel, status.phase, status.indexed, status.fault,
                  status.configuredMask);
    Link::send(Serial2, status);
    lastStatus = now;
  } else if (now - lastStatus >= STATUS_MS) {
    Link::send(Serial2, status);
    lastStatus = now;
  }
}
}

void setup() {
  Motion::begin();
}
// FOREGROUND CONTROL LOOP (A7/A8). Read a valid UART event before dispatching
// the current phase. A stop or session change therefore precedes motion service.
// Service the phase even when no frame arrived. Encoder and timer interrupts
// continue independently of this loop and of TFT drawing on the other board.
void loop() {
  using namespace Motion;
  const uint32_t now = millis();
  // Service between successive commands, including one state pass when the UART is quiet.
  for (uint8_t frames = 0; frames <= 8; ++frames) {
    Link::Control event{};
    const bool received = frames < 8 && checkControlFrame(event);
    if (received)
      control(event, now); // STOP or a new session takes effect before foreground motion.
    switch (status.phase) {
      case SPINNING: serviceSpinState(now); break;
      case ADVANCING:
      case DONE: servicePositionState(now); break;
      case IDLE:
      case FAULT: break; // Drive remains off until a valid new request.
      default: fault(ABORTED); break;
    }
    if (!received) break;
  }
  serviceStatus(now);
  serviceUsbFaultQuery();
}
