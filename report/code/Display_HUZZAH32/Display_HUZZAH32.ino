/*
  Three-canister dispenser • micro-USB display controller (Adafruit ESP32 Feather).
  Beam.h selects the common outlet detector. The HX711 remains available for diagnostics.
  The motor board completes each bounded encoder move. The display counts optical passages
  through the move and settling interval. Extra or ambiguous passages stop the job.
  Supervised inert demos retry clean misses for a limited time per item. Every item requires its own crossing.
  Back stops a job for inspection. Interrupted or missed jobs are never replayed.
*/
// Reading order: setup() and loop() below, then DispenseCycle.ino for the motion and pickup states.
// Hardware.cpp connects the clock, serial link and scale. Beam.cpp records edges at the chute.
// Course references: Lab 7 button event checkers and Lab 8 speaker/door alarm state machines.
#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32) && !defined(ARDUINO_FEATHER_ESP32)
#error "For this display sketch, select Adafruit ESP32 Feather (original micro-USB HUZZAH32)."
#endif
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <Preferences.h>
#include <time.h>
#include <math.h>
#include <stddef.h>
#include "Hardware.h"
#include "Beam.h"
#include "PickupReminder.h"
#include "PickupPhone.h"
#include "DisplaySettings.h"
#include "BufferedDisplay.h"
#include "SurprisePhoto.h"
using namespace DisplaySettings;

constexpr uint8_t TFT_CLK = 5, TFT_MOSI = 18, TFT_CS = 17, TFT_DC = 13;
constexpr uint8_t PIN_POT = 32, PIN_SELECT = 19, PIN_BACK = 26;
Adafruit_ILI9341 panel(&SPI, TFT_DC, TFT_CS, -1);
BufferedDisplay tft(panel);
Preferences prefs;

const int TITLE_H = 40;
const int ROW_H = 34;
const int LIST_BOTTOM = 218;

// Persistent schedule format. Legacy four-byte rows have NO known canister.
struct Dose {
  uint8_t days, hour, minute, qty, wheel;
};
static_assert(sizeof(Dose) == 5, "Unexpected schedule layout");
constexpr int MAX_DOSES = 12;
struct ScheduleStore {
  uint32_t magic;
  uint16_t version;
  uint8_t count, reserved;
  Dose entries[MAX_DOSES];
  uint32_t checksum;
};
constexpr uint32_t STORE_MAGIC = 0x50494C33UL;
constexpr uint16_t STORE_VERSION = 3;
Dose doses[MAX_DOSES]{};
int doseCount = 0;
Dose draft{};
int editIndex = -1, actionIndex = -1;
const uint8_t EVERY_DAY = 0x7F, WEEKDAYS = 0x1F, WEEKENDS = 0x60;
const char *DAY2[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
const char DAY1[] = "MTWTFSS";
const char *WDAY[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
const char *WDAY_LONG[] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
                           "Thursday", "Friday", "Saturday"};
const char *MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

// Two levels of navigation: State selects the behavior of the machine. Screen selects a page inside Settings.
// Calibration is a separate mode flag. Entering it sets ST_IDLE and pauses the schedule dispatcher.
enum State { ST_IDLE, ST_SETTINGS, ST_DISPENSING, ST_CHECKING, ST_WEIGHING, ST_WAITING, ST_ALARM, ST_BOWL_READY, ST_GROUP_HANDOFF };
enum Screen {
  SCR_MAIN,
  SCR_WHEEL,
  SCR_DAYS,
  SCR_HOUR,
  SCR_MINUTE,
  SCR_QTY,
  SCR_CONFIRM,
  SCR_VIEW,
  SCR_DOSE,
  SCR_DELETE,
  SCR_CLEAR,
  SCR_MESSAGE,
  SCR_MANUAL_WHEEL,
  SCR_MANUAL_QTY,
  SCR_MANUAL_CONFIRM,
  SCR_TARE, SCR_ARM_BOWL, SCR_INERT_RETRIES, SCR_TARE_RESULT, SCR_SURPRISE
};
enum BtnEvent { BTN_NONE, BTN_SHORT, BTN_LONG };
// Keep the knob positions and their actions in the same order as the visible menu.
enum MainMenuItem {
  MAIN_CALIBRATION, MAIN_ADD, MAIN_VIEW, MAIN_CLEAR, MAIN_DISPENSE, MAIN_REVIEW,
  MAIN_ZERO, MAIN_SURPRISE, MAIN_ARM, MAIN_INERT_RETRIES, MAIN_CLOCK, MAIN_ITEM_COUNT
};
struct Button {
  uint8_t pin;
  bool stable = HIGH, lastRead = HIGH, armed = false, holdFired = false;
  uint32_t changed = 0, pressedAt = 0;
};
Button selBtn{PIN_SELECT}, backBtn{PIN_BACK};
State state = ST_IDLE;
Screen screen = SCR_MAIN;
uint32_t stateStartMs = 0, messageUntil = 0, lastKnobMs = 0;
bool messageToIdle = false;
int armConfirmChoice = 1; // The opposite of the knob position on entry to the arm menu.
bool lastShownBowlArmed = false;
static bool menuTareAccepted = false, menuTareDrawn = false;
static HW::TareResult menuTareShown = HW::TareResult::None;
int sel = -1, listCount = 0, listTop = 0, listY = 48, rowsVisible = 5, pickN = 0;
char listBuf[MAX_DOSES + 1][28];
int8_t rowCheck[MAX_DOSES + 1];
uint8_t manualWheel = 1, manualQty = 1, activeWheel = 0, requestedQty = 0;
// Three separate counts: requestedQty is the goal, detectedDrops is the number of accepted crossings,
// and nudgeAttempt counts bounded wheel moves while looking for the next crossing.
uint8_t detectedDrops = 0, nudgeAttempt = 0;
uint32_t jobStartedMs = 0, reminderAt = 0;
uint32_t lastIdlePollMs = 0;
int lastIdleMinute = -1, lastSetupBits = -1;
bool activeJob = false, countConfirmed = false, storageReady = false, pendingInspection = false;
bool scheduleNotice = false, clockWentBackward = false;
bool scheduleClockInterrupted = false;
uint64_t lastAttemptMinute = 0, lastObservedMinute = 0, lastTaken = 0;
char alarmMsg[32] = "";
Dose batch[MAX_DOSES]{};
uint8_t batchCount = 0, batchNext = 0;
uint32_t batchStartedMs = 0, batchWaitMs = 0;
unsigned groupConfirmedPieces = 0, groupRequestedPieces = 0; // Up to three canisters per scheduled group.

// The pickup reminder observes the whole physical bowl, including consecutive
// canisters in the same delivery. Only optical passages can increase this count.
PickupReminder::Watch pickupWatch;
uint16_t pickupPieces = 0;
uint32_t pickupPassagesSeen = 0;

void clearPickupWatch() {
  pickupWatch.clear();
  pickupPieces = 0;
  PickupPhone::cancel();
}

// This observer reads the HX711 without taring it or changing a dispense state.
// The clock for each watch starts at the last restoration of the outlet beam.
void servicePickupReminder() {
  if (!pickupWatch.watching()) return;
  static uint32_t lastCheck = 0;
  const uint32_t now = millis();
  if (now - lastCheck < 100) return;
  lastCheck = now;
  HW::WeightWindow sample{};
  PickupReminder::Window relative{};
  const bool available = HW::relativeWindowSince(pickupWatch.lastDropAt(), sample);
  if (available)
    relative = {sample.grams, sample.span, sample.firstAt, sample.lastAt, sample.continuity};
  const auto alert = pickupWatch.update(now, available ? &relative : nullptr);
  if (alert != PickupReminder::Alert::None) {
    const bool stable = alert == PickupReminder::Alert::Unchanged;
    Serial.printf("PICKUP reminder: %u beam passages; %s.\n", unsigned(pickupPieces),
                  stable ? "no sustained weight decrease" : "scale could not verify pickup");
    PickupPhone::queue(uint8_t(min(uint16_t(255), pickupPieces)), stable);
  }
}

// Explicit declarations also document the event-checker/service boundary.
void enterIdle();
void enterSettings();
void enterScreen(Screen s);
void enterAlarm(const char *msg);
void startDispense(uint8_t wheel, uint8_t qty);
void startDispenseRoute(uint8_t wheel, uint8_t qty, bool manualSelected);
bool armScheduledBowl();
void invalidateScheduledBowl();
void serviceDemoArm(bool stopping);
bool scheduledBowlMatches(const Beam::Snapshot &s);
void printSchedule();
bool inCalibration = true;
bool inertDemoRetries = false; // Only enabled by physical confirmation, never stored across power cycles.
bool calibrationDose = false; // ST_IDLE means queued; all dose states still use the usual handlers.
uint8_t calibrationQty = 1;
bool beamProven();
bool beamTestAllowsDispense();
void bowlReadyLoop(BtnEvent e);
void groupHandoffLoop(bool stopRequested);
void openCalibration();
void benchStop(const char *message);
void calibrationLoop(BtnEvent e);
bool handleSetupCommand(const char *line);
bool saveSchedule(const Dose *data, int count);
bool validDose(const Dose &d, bool allowUnassigned);
bool overlapsSchedule(const Dose &d, int ignore);

// EVENT CHECKER: debounce each contact and return the press or release event once.
// Lab 7 application: buttons are polled. A short Select is reported on release. A held Select or a
// debounced Back press yields BTN_LONG. backHeld() can inhibit motion immediately on first contact.
BtnEvent updateButton(Button &b, bool immediate = false) {
  const bool raw = digitalRead(b.pin);
  const uint32_t now = millis();
  if (raw != b.lastRead) {
    b.changed = now;
    b.lastRead = raw;
  }
  if (now - b.changed < BUTTON_DEBOUNCE_MS)
    return BTN_NONE;
  if (!b.armed) {
    b.stable = raw;
    if (raw == HIGH)
      b.armed = true;
    return BTN_NONE;
  }
  BtnEvent e = BTN_NONE;
  if (raw != b.stable) {
    b.stable = raw;
    if (raw == LOW) {
      b.pressedAt = now;
      b.holdFired = false;
      if (immediate)
        e = BTN_LONG;
    } else if (!immediate && !b.holdFired)
      e = BTN_SHORT;
  }
  if (!immediate && b.stable == LOW && !b.holdFired && now - b.pressedAt >= SELECT_HOLD_MS) {
    b.holdFired = true;
    e = BTN_LONG;
  }
  return e;
}
// EVENT CHECKER: block a motor start on first contact and until Back is stably released.
bool backHeld() {
  return backBtn.lastRead == LOW || backBtn.stable == LOW || digitalRead(PIN_BACK) == LOW;
}

bool isPicker(Screen s) {
  return s == SCR_HOUR || s == SCR_MINUTE || s == SCR_QTY || s == SCR_WHEEL ||
         s == SCR_MANUAL_WHEEL || s == SCR_MANUAL_QTY;
}
void formatTime(uint8_t h, uint8_t m, char *out) {
  const int h12 = h % 12 ? h % 12 : 12;
  sprintf(out, "%d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
}
void daysText(uint8_t m, char *out) {
  if (m == EVERY_DAY) {
    strcpy(out, "Every day");
    return;
  }
  if (m == WEEKDAYS) {
    strcpy(out, "Weekdays");
    return;
  }
  if (m == WEEKENDS) {
    strcpy(out, "Weekends");
    return;
  }
  out[0] = 0;
  for (int i = 0; i < 7; i++)
    if (m & (1 << i)) {
      if (out[0])
        strcat(out, " ");
      strcat(out, DAY2[i]);
    }
}
void daysPattern(uint8_t m, char *out) {
  for (int i = 0; i < 7; i++)
    out[i] = (m & (1 << i)) ? DAY1[i] : '-';
  out[7] = 0;
}
void doseLine(const Dose &d, char *out) {
  char t[12], p[8];
  formatTime(d.hour, d.minute, t);
  daysPattern(d.days, p);
  snprintf(out, 28, "C%c %s %s x%u", d.wheel ? char('0' + d.wheel) : '?', p, t, d.qty);
}
// PURE CHECKERS: schedule validity and overlapping days/minutes.
bool validDose(const Dose &d, bool allowUnassigned) {
  return d.days && !(d.days & 0x80) && d.hour < 24 && d.minute < 60 && d.qty >= 1 && d.qty <= MAX_PIECES_PER_DOSE &&
         (Link::validCanister(d.wheel) || (allowUnassigned && d.wheel == 0));
}
bool overlapsSchedule(const Dose &d, int ignore) {
  for (int i = 0; i < doseCount; i++)
    if (i != ignore && doses[i].wheel && d.wheel == doses[i].wheel && (d.days & doses[i].days) &&
        d.hour == doses[i].hour && d.minute == doses[i].minute)
      return true;
  return false;
}
uint32_t storeChecksum(const ScheduleStore &s) {
  const uint8_t *p = reinterpret_cast<const uint8_t *>(&s);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(ScheduleStore, checksum); i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}
// SERVICE: persist one versioned blob, then replace RAM only after successful write.
bool saveSchedule(const Dose *data, int count) {
  if (!storageReady || count < 0 || count > MAX_DOSES)
    return false;
  ScheduleStore s{};
  s.magic = STORE_MAGIC;
  s.version = STORE_VERSION;
  s.count = count;
  for (int i = 0; i < count; i++) {
    if (!validDose(data[i], true))
      return false;
    s.entries[i] = data[i];
  }
  for (int i = 1; i < count; i++) {
    Dose d = s.entries[i];
    int j = i - 1;
    while (j >= 0 && s.entries[j].hour * 60 + s.entries[j].minute > d.hour * 60 + d.minute) {
      s.entries[j + 1] = s.entries[j];
      j--;
    }
    s.entries[j + 1] = d;
  }
  s.checksum = storeChecksum(s);
  if (prefs.putBytes("store3", &s, sizeof(s)) != sizeof(s))
    return false;
  memcpy(doses, s.entries, sizeof(doses));
  doseCount = count;
  return true;
}
// SERVICE: legacy rows become C? and cannot trigger until deliberately edited.
void loadSchedule() {
  lastAttemptMinute = prefs.getULong64("lastMin", 0);
  lastTaken = prefs.getULong64("clearedAt", 0);
  pendingInspection = prefs.getBool("pending", false);
  scheduleNotice = prefs.getBool("missed", false);
  if (prefs.getBool("batch", false)) {
    // A snapshot queue is deliberately not replayed after a restart.
    pendingInspection = true;
    scheduleNotice = true;
    if (prefs.putBool("pending", true) != 1 || prefs.putBool("missed", true) != 1 ||
        prefs.putBool("batch", false) != 1)
      storageReady = false;
    Serial.println(
        "RESTART: interrupted dose group discarded; inspect bowl and review missing doses.");
  }
  const size_t bytes = prefs.getBytesLength("store3");
  if (bytes) {
    ScheduleStore s{};
    if (bytes != sizeof(s) || prefs.getBytes("store3", &s, sizeof(s)) != sizeof(s) ||
        s.magic != STORE_MAGIC || s.version != STORE_VERSION || s.count > MAX_DOSES ||
        s.checksum != storeChecksum(s)) {
      storageReady = false;
      return;
    }
    // Older store3 files allowed C1–C6. Preserve each retired canister's
    // schedule as C? so an operator can edit or delete it without firing it.
    constexpr uint8_t legacyCanisterCount = 6;
    bool migrated = false;
    for (int i = 0; i < s.count; i++) {
      Dose &d = s.entries[i];
      if (d.wheel > Link::CANISTER_COUNT && d.wheel <= legacyCanisterCount) {
        d.wheel = 0;
        migrated = true;
      }
      if (!validDose(d, true)) {
        storageReady = false;
        return;
      }
    }
    memcpy(doses, s.entries, sizeof(doses));
    doseCount = s.count;
    // Even structurally valid data must not bypass the overlap policy.
    for (int i = 0; i < doseCount; i++)
      if (doses[i].wheel && overlapsSchedule(doses[i], i)) {
        storageReady = false;
        return;
      }
    if (migrated) {
      Serial.println("Retired canisters: schedules marked C? are paused. Use View schedule to edit or delete them.");
      if (!saveSchedule(doses, doseCount))
        storageReady = false;
    }
    return;
  }
  const int oldCount = prefs.getUChar("count", 0);
  const size_t oldBytes = prefs.getBytesLength("doses");
  if (oldCount < 0 || oldCount > MAX_DOSES) {
    storageReady = false;
    return;
  }
  if (oldCount) {
    uint8_t old[MAX_DOSES * 4]{};
    if (oldBytes != size_t(oldCount * 4) || prefs.getBytes("doses", old, sizeof(old)) != oldBytes) {
      storageReady = false;
      return;
    }
    for (int i = 0; i < oldCount; i++) {
      Dose d{old[i * 4], old[i * 4 + 1], old[i * 4 + 2], old[i * 4 + 3], 0};
      if (!validDose(d, true)) {
        storageReady = false;
        return;
      }
      doses[doseCount++] = d;
    }
    Serial.println("MIGRATION: legacy schedules are UNASSIGNED; edit each to choose its canister.");
    if (!saveSchedule(doses, doseCount))
      storageReady = false;
  }
}
void printSchedule() {
  Serial.printf("Schedule: %d entries; C? entries are disabled.\n", doseCount);
  char line[28];
  for (int i = 0; i < doseCount; i++) {
    doseLine(doses[i], line);
    Serial.println(line);
  }
}
uint64_t minuteKey(struct tm t) {
  const time_t now = mktime(&t);
  return now > 0 ? uint64_t(now) / 60ULL : 0;
}
// SERVICE: visible persistent missed-dose alert. No automatic replacement dose.
void markMissed(const char *why) {
  scheduleNotice = true;
  if (prefs.putBool("missed", true) != 1)
    storageReady = false;
  Serial.printf("SCHEDULE MISSED / inspect: %s. No automatic retry.\n", why);
}
// ---------- Drawing basics ----------
void drawHeart(int x, int y, int r, uint16_t c) {
  tft.fillCircle(x - r, y, r, c);
  tft.fillCircle(x + r, y, r, c);
  tft.fillTriangle(x - 2 * r, y + r / 3, x + 2 * r, y + r / 3, x, y + 2 * r + r / 2, c);
}

void drawTitleColor(const char *title, uint16_t bar) {
  tft.fillRect(0, 0, 320, TITLE_H, bar);
  tft.setTextColor(COL_HI_TEXT);
  tft.setTextSize(2);
  tft.setCursor(12, 12);
  tft.print(title);
  drawHeart(298, 15, 5, COL_HI_TEXT);
}

void drawTitle(const char *title) {
  drawTitleColor(title, COL_TITLE);
}

void drawHintColor(const char *hint, uint16_t color) {
  tft.fillRect(0, 222, 320, 18, COL_BG);
  tft.setTextColor(color);
  tft.setTextSize(1);
  tft.setCursor(10, 228);
  tft.print(hint);
}

void drawHint(const char *hint) {
  drawHintColor(hint, COL_HINT);
}

// Prints text centered across the screen
void centerText(const char *s, int y, int size, uint16_t color) {
  while (size > 1 && (int)strlen(s) * 6 * size > 308)
    --size;
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.setCursor((320 - (int)strlen(s) * 6 * size) / 2, y);
  tft.print(s);
}

// IDLE AND SCHEDULING
int nextDose(const struct tm &t, int &daysAhead) {
  const int nowMin = t.tm_hour * 60 + t.tm_min;
  int best = -1, bestMins = 100000;
  for (int i = 0; i < doseCount; i++) {
    if (!Link::validCanister(doses[i].wheel))
      continue;
    for (int off = 0; off < 8; off++) {
      const int wday = (t.tm_wday + off) % 7;
      const uint8_t bit = 1 << ((wday + 6) % 7);
      if (!(doses[i].days & bit))
        continue;
      int mins = off * 1440 + doses[i].hour * 60 + doses[i].minute - nowMin;
      if (mins < 0)
        continue;
      // Already attempted this minute: show the next occurrence instead.
      if (mins == 0 && minuteKey(t) <= lastAttemptMinute)
        continue;
      if (mins < bestMins) {
        bestMins = mins;
        best = i;
        daysAhead = off;
      }
      break;
    }
  }
  return best;
}
int setupBits() {
  struct tm t {};
  int bits = (!HW::linkReady() ? 1 : 0) | (!beamTestAllowsDispense() || !Beam::snapshot().ready ? 2 : 0) |
             (!HW::clockNow(t) ? 4 : 0);
  if (!storageReady)
    bits |= 8;
  for (int i = 0; i < doseCount; i++)
    if (!doses[i].wheel)
      bits |= 16;
  if (HW::linkReady() && HW::status.configuredMask == 0)
    bits |= 128;
  if (scheduleNotice)
    bits |= 32;
  if (clockWentBackward)
    bits |= 64;
  return bits;
}
void drawIdleBody() {
  struct tm t {};
  const bool clock = HW::clockNow(t);
  char buf[48], tt[12];
  tft.fillRect(0, TITLE_H, 320, 222 - TITLE_H, COL_BG);
  if (clock) {
    formatTime(t.tm_hour, t.tm_min, tt);
    centerText(tt, 56, 5, COL_TEXT);
    snprintf(buf, sizeof(buf), "%s, %s %d", WDAY_LONG[t.tm_wday], MONTHS[t.tm_mon], t.tm_mday);
    centerText(buf, 104, 2, COL_HINT);
    int ahead = 0, n = nextDose(t, ahead);
    if (n < 0)
      centerText("No active schedules", 140, 2, COL_TITLE);
    else {
      char when[12];
      formatTime(doses[n].hour, doses[n].minute, when);
      if (ahead == 0)
        snprintf(buf, sizeof(buf), "Next C%u: %s x%u", doses[n].wheel, when, doses[n].qty);
      else
        snprintf(buf, sizeof(buf), "C%u %s %s x%u", doses[n].wheel, WDAY[(t.tm_wday + ahead) % 7],
                 when, doses[n].qty);
      centerText(buf, 140, 2, COL_TITLE);
    }
  } else {
    centerText("Clock setup needed", 64, 2, COL_WARN);
    centerText("Schedules are paused", 104, 2, COL_HINT);
    centerText("USB: HELP / clock setup", 140, 1, COL_HINT);
  }
  if (lastTaken) {
    const time_t stamp = time_t(lastTaken);
    struct tm lt {};
    localtime_r(&stamp, &lt);
    formatTime(lt.tm_hour, lt.tm_min, tt);
    snprintf(buf, sizeof(buf), "Last cleared: %s %s", WDAY[lt.tm_wday], tt);
    centerText(buf, 176, 2, COL_HINT);
  }
  if (batchCount && batchNext < batchCount) {
    tft.fillRect(0, 136, 320, 64, COL_BG);
    snprintf(buf, sizeof(buf), "Next in group: C%u x%u", batch[batchNext].wheel,
             batch[batchNext].qty);
    centerText(buf, 140, 2, COL_TITLE);
    centerText("Empty bowl to continue", 176, 2, COL_HINT);
  }
  const int bits = setupBits();
  lastSetupBits = bits;
  lastShownBowlArmed = scheduledBowlMatches(Beam::snapshot());
  const char *status = lastShownBowlArmed ? "Empty bowl armed for next schedule" : "Schedules: zero or arm an empty bowl";
  if (inertDemoRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS)
    status = lastShownBowlArmed ? "Next demo starts at the saved time"
                                : "Menu > Arm empty bowl before due time";
  if (BEAM_DEMO_DEFAULT) status = "Saved doses start at the scheduled time";
  if (bits & 8)
    status = "Storage error: no dispensing";
  else if (bits & 1)
    status = "Motor link setup needed";
  else if (bits & 2)
    status = beamTestAllowsDispense() ? "Clear the outlet beam" : "Check outlet beam in Calibration";
  else if (bits & 128)
    status = "Set up wheels in motor settings";
  else if (bits & 64)
    status = "Clock moved back: inspect schedule";
  else if (bits & 32)
    status = "MISSED DOSE: review menu alert / USB log";
  else if (bits & 16)
    status = "C? schedules: edit to assign canister";
  centerText(status, 205, 1, bits ? COL_WARN : COL_HINT);
  if (BEAM_DEMO_DEFAULT || inertDemoRetries) {
    snprintf(buf, sizeof(buf), "INERT DEMO ONLY - %u beam attempts per item", unsigned(Link::MAX_DEMO_ATTEMPTS));
    centerText(buf, 194, 1, COL_WARN);
  }
}
// SERVICE S01: return to idle only after a completed inspection/acknowledgement.
void enterIdle() {
  if (calibrationDose) {
    openCalibration();
    Serial.println("Returned to calibration. Schedules remain paused.");
    return;
  }
  HW::stop();
  activeJob = false;
  state = ST_IDLE;
  stateStartMs = millis();
  tft.fillScreen(COL_BG);
  drawTitle("Pill Dispenser");
  drawIdleBody();
  drawHint(batchCount ? "Empty bowl for next canister. BACK: cancel group"
                      : "SELECT: menu & settings   BACK: cancel");
  struct tm t {};
  lastIdleMinute = HW::clockNow(t) ? t.tm_min : -1;
  Serial.println("STATE 0: Idling");
}
struct ScheduleEvent {
  uint64_t minute;
  bool backward, gap, conflict;
  uint8_t count;
  Dose due[MAX_DOSES];
};
bool checkSchedule(ScheduleEvent &event);
void serviceSchedule(const ScheduleEvent &event, bool stopRequested);
void discardRemainingBatch(const char *reason);

// EVENT CHECKER E01: report a new clock minute and its matching rows in saved schedule order.
bool checkSchedule(ScheduleEvent &event) {
  struct tm t {};
  if (!HW::clockNow(t)) {
    if (BEAM_DEMO_DEFAULT) scheduleClockInterrupted = true;
    return false;
  }
  const uint64_t key = minuteKey(t);
  if (!key) return false;
  const bool discontinuous = BEAM_DEMO_DEFAULT && (scheduleClockInterrupted || !lastObservedMinute);
  scheduleClockInterrupted = false;
  if (key == lastObservedMinute)
    return false;
  event = {};
  event.minute = key;
  event.backward = lastObservedMinute && key < lastObservedMinute;
  event.gap = discontinuous || (lastObservedMinute && key > lastObservedMinute + 1);
  if (key <= lastAttemptMinute)
    return true;
  const uint8_t bit = 1 << ((t.tm_wday + 6) % 7);
  uint8_t wheels = 0;
  for (int i = 0; i < doseCount; i++)
    if (Link::validCanister(doses[i].wheel) && (doses[i].days & bit) && doses[i].hour == t.tm_hour &&
        doses[i].minute == t.tm_min) {
      const uint8_t wheelBit = 1 << (doses[i].wheel - 1);
      if (wheels & wheelBit)
        event.conflict = true;
      wheels |= wheelBit;
      event.due[event.count++] = doses[i];
    }
  return true;
}

// Read-only browsing is safe to interrupt. Editing, scale tests, manual
// confirmations, pickup and commissioning screens never dispatch a schedule.
bool canStartScheduleFromScreen() {
  if (inCalibration || activeJob) return false;
  if (state == ST_IDLE) return true;
  if (!BEAM_DEMO_DEFAULT || state != ST_SETTINGS) return false;
  return screen == SCR_MAIN || screen == SCR_VIEW || screen == SCR_DOSE || screen == SCR_SURPRISE ||
         (screen == SCR_MESSAGE && messageToIdle);
}
// SERVICE for E01: consume the minute even if a job cannot be started.
void serviceSchedule(const ScheduleEvent &event, bool stopRequested) {
  const bool hadClockMinute = lastObservedMinute != 0;
  lastObservedMinute = event.minute;
  if ((event.backward || event.gap) && inertDemoRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS)
    invalidateScheduledBowl(); // A clock correction cannot make an old demo arm start the motor.
  if (event.backward) {
    clockWentBackward = true;
    markMissed("clock moved backward; past attempts will not be repeated");
  } else if (event.gap && hadClockMinute) {
    markMissed("clock gap: review doses during the missing interval");
  }
  if (!event.count)
    return;
  const bool available =
      canStartScheduleFromScreen() && !pendingInspection && !batchCount && !clockWentBackward &&
      !event.conflict && !(BEAM_DEMO_DEFAULT && event.gap);
  // Record an interruption marker BEFORE the minute highwater. A reset in the
  // two-write window therefore raises inspection instead of losing a group silently.
  if (!storageReady) {
    enterAlarm("STORAGE ERROR");
    return;
  }
  if (available) {
    if (prefs.putBool("batch", true) != 1) {
      storageReady = false;
      enterAlarm("STORAGE ERROR");
      return;
    }
  } else {
    markMissed(event.conflict ? "duplicate canister/time" : (BEAM_DEMO_DEFAULT && event.gap) ?
                                "clock discontinuity; no catch-up"
                              : (clockWentBackward ? "clock correction needs review"
                                                   : "dispenser busy / inspection pending"));
  }
  if (!storageReady || prefs.putULong64("lastMin", event.minute) != sizeof(uint64_t)) {
    storageReady = false;
    enterAlarm("STORAGE ERROR");
    return;
  }
  lastAttemptMinute = event.minute;
  if (!available) {
    if (event.conflict)
      enterAlarm("SCHEDULE CONFLICT");
    return;
  }
  memcpy(batch, event.due, sizeof(batch));
  batchCount = event.count;
  batchNext = 0;
  // The minute is already consumed. A Back sampled before or during the flash writes
  // cancels every member, including the first, before it can request motion.
  if (stopRequested || backHeld()) {
    discardRemainingBatch("Back pressed at scheduled time");
    if (!storageReady)
      enterAlarm("STORAGE ERROR");
    return;
  }
  batchNext = 1;
  batchStartedMs = millis();
  if (BEAM_DEMO_DEFAULT) {
    groupConfirmedPieces = 0;
    groupRequestedPieces = 0;
    for (uint8_t i = 0; i < batchCount; ++i) groupRequestedPieces += batch[i].qty;
    // Avoid a partial group when a later saved row names an unavailable wheel.
    for (uint8_t i = 0; i < batchCount; ++i) {
      if (!HW::linkReady() || !HW::linkAlive()) { enterAlarm("LINK NOT READY"); return; }
      if (!HW::wheelConfigured(batch[i].wheel)) { enterAlarm("WHEEL NOT SET UP"); return; }
    }
  }
  Serial.printf("SCHEDULE group: %u canister(s), sequential jobs, %lu s start window.\n", batchCount,
                (unsigned long)(BATCH_START_WINDOW_MS / 1000));
  startDispense(batch[0].wheel, batch[0].qty);
}
// SERVICE: cancel only future members; the currently active job retains its inspection marker.
void discardRemainingBatch(const char *reason) {
  if (!batchCount)
    return;
  Serial.printf("GROUP stopped: %s; %u unstarted canister jobs require manual review.\n", reason,
                unsigned(batchCount - batchNext));
  markMissed(reason);
  batchCount = 0;
  batchNext = 0;
  // Preserve the restart marker if saving the missed notice or inspection lock failed.
  if (storageReady && prefs.putBool("batch", false) != 1)
    storageReady = false;
}
struct QueuedBatchEvent {
  enum Action { None, Wait, Start, Alarm } action;
  const char *reason;
};
QueuedBatchEvent checkQueuedBatch(bool stopRequested);
bool serviceQueuedBatch(const QueuedBatchEvent &event);

// EVENT CHECKER E05: require a stopped motor and a clear outlet before prompting for an empty bowl.
QueuedBatchEvent checkQueuedBatch(bool stopRequested) {
  if (!batchCount)
    return {QueuedBatchEvent::None, nullptr};
  if (stopRequested)
    return {QueuedBatchEvent::Alarm, "GROUP CANCELLED"};
  if (millis() - batchStartedMs >= BATCH_START_WINDOW_MS)
    return {QueuedBatchEvent::Alarm, "GROUP EXPIRED"};
  if (batchNext >= batchCount)
    return {QueuedBatchEvent::None, nullptr};
  if (!HW::linkAlive())
    return {QueuedBatchEvent::Alarm, "LINK LOST"};
  if (!beamTestAllowsDispense())
    return {QueuedBatchEvent::Alarm, "TEST BEAM IN SETUP"};
  if (!Beam::snapshot().ready)
    return {QueuedBatchEvent::Alarm, "CHECK OUTLET BEAM"};
  if (!HW::linkReady() || HW::status.phase != 0) {
    if (millis() - batchWaitMs >= NEXT_IDLE_TIMEOUT_MS)
      return {QueuedBatchEvent::Alarm, "STOP NOT CONFIRMED"};
    return {QueuedBatchEvent::Wait, nullptr};
  }
  return {QueuedBatchEvent::Start, nullptr};
}

// SERVICE for E05: hold the queue, start its next job or stop the group for inspection.
bool serviceQueuedBatch(const QueuedBatchEvent &event) {
  if (event.action == QueuedBatchEvent::None)
    return false;
  if (event.action == QueuedBatchEvent::Alarm)
    enterAlarm(event.reason);
  if (event.action == QueuedBatchEvent::Start) {
    if (backHeld()) {
      enterAlarm("GROUP CANCELLED");
    } else {
      const Dose next = batch[batchNext++];
      startDispense(next.wheel, next.qty);
    }
  }
  return true;
}
void idleLoop(BtnEvent e, bool stopRequested) {
  if (serviceQueuedBatch(checkQueuedBatch(stopRequested)))
    return;
  if (e == BTN_SHORT && !stopRequested) {
    enterSettings();
    return;
  }
  if (millis() - lastIdlePollMs < 1000)
    return;
  lastIdlePollMs = millis();
  struct tm t {};
  const int minute = HW::clockNow(t) ? t.tm_min : -1;
  if (minute != lastIdleMinute || setupBits() != lastSetupBits ||
      (inertDemoRetries && lastShownBowlArmed != scheduledBowlMatches(Beam::snapshot()))) {
    lastIdleMinute = minute;
    drawIdleBody();
  }
}
// Analog input (Lab 1): average 16 ADC samples of the knob. knobIndex() then maps this to a choice
// and adds hysteresis so a stationary knob near a boundary does not repeatedly flip the selection.
int readKnobRaw() {
  long s = 0;
  for (int i = 0; i < 16; i++)
    s += analogRead(PIN_POT);
  return s / 16;
}

// EVENT CHECKER: read the knob and report the selected row using hysteresis.
int knobIndex(int n, int current) {
  if (n <= 0)
    return -1;
  int raw = readKnobRaw();
  float zone = 4096.0 / n;
  int idx = constrain((int)(raw / zone), 0, n - 1);
  if (current >= 0 && current < n && idx != current) {
    float lo = current * zone - zone * 0.25;
    float hi = (current + 1) * zone + zone * 0.25;
    if (raw > lo && raw < hi)
      return current;
  }
  return idx;
}

void drawRow(int i, bool highlighted) {
  int row = i - listTop;
  if (i < 0 || row < 0 || row >= rowsVisible)
    return;
  int y = listY + row * ROW_H;
  tft.fillRect(0, y, 320, ROW_H - 2, COL_BG);
  if (highlighted)
    tft.fillRoundRect(6, y, 308, ROW_H - 4, 10, COL_HI);
  int tx = 18;
  if (rowCheck[i] >= 0) {
    int bx = 16, by = y + 5;
    uint16_t boxCol = highlighted ? COL_HI_TEXT : COL_TITLE;
    if (rowCheck[i]) {
      tft.fillRoundRect(bx, by, 20, 20, 5, boxCol);
      uint16_t tick = highlighted ? COL_HI : COL_HI_TEXT;
      tft.drawLine(bx + 4, by + 10, bx + 8, by + 15, tick);
      tft.drawLine(bx + 5, by + 10, bx + 9, by + 15, tick);
      tft.drawLine(bx + 8, by + 15, bx + 16, by + 5, tick);
      tft.drawLine(bx + 9, by + 15, bx + 17, by + 5, tick);
    } else {
      tft.drawRoundRect(bx, by, 20, 20, 5, boxCol);
      tft.drawRoundRect(bx + 1, by + 1, 18, 18, 4, boxCol);
    }
    tx = 46;
  }
  tft.setTextColor(highlighted ? COL_HI_TEXT : COL_TEXT);
  tft.setTextSize(2);
  tft.setCursor(tx, y + 8);
  tft.print(listBuf[i]);
}

void drawListAll() {
  for (int i = listTop; i < listCount && i < listTop + rowsVisible; i++)
    drawRow(i, i == sel);
}

// SERVICE: move the highlight after the knob selects a different row.
void moveListSelection(int newSel) {
  if (newSel == sel)
    return;
  int old = sel;
  sel = newSel;
  if (sel < listTop) {
    listTop = sel;
    drawListAll();
  } else if (sel >= listTop + rowsVisible) {
    listTop = sel - rowsVisible + 1;
    drawListAll();
  } else {
    drawRow(old, false);
    drawRow(sel, true);
  }
}

void setList(const char *const items[], int n) {
  listCount = n;
  for (int i = 0; i < n; i++) {
    strncpy(listBuf[i], items[i], 27);
    listBuf[i][27] = '\0';
    rowCheck[i] = -1;
  }
}

void setDayChecks() {
  rowCheck[0] = -1;
  rowCheck[1] = (draft.days == EVERY_DAY);
  rowCheck[2] = (draft.days == WEEKDAYS);
  rowCheck[3] = (draft.days == WEEKENDS);
  for (int i = 0; i < 7; i++)
    rowCheck[4 + i] = (draft.days >> i) & 1;
}

void pickerLabel(int i, char *out) {
  switch (screen) {
  case SCR_HOUR: {
    int h12 = i % 12;
    if (h12 == 0)
      h12 = 12;
    sprintf(out, "%d %s", h12, i < 12 ? "AM" : "PM");
    break;
  }
  case SCR_MINUTE:
    formatTime(draft.hour, i * MINUTE_STEP, out);
    break;
  case SCR_QTY:
    sprintf(out, "%d pill%s", i + 1, i == 0 ? "" : "s");
    break;
  case SCR_WHEEL:
  case SCR_MANUAL_WHEEL:
    sprintf(out, "Canister %d", i + 1);
    break;
  case SCR_MANUAL_QTY:
    sprintf(out, "%d pill%s", i + 1, i == 0 ? "" : "s");
    break;
  default:
    out[0] = '\0';
  }
}

void drawPickerValue() {
  char buf[16];
  pickerLabel(sel, buf);
  tft.fillRect(0, 95, 320, 50, COL_BG);
  centerText(buf, 104, 4, COL_TEXT);
  int x0 = 40, barW = 240, segW = barW / pickN;
  tft.fillRoundRect(x0, 165, barW, 10, 5, COL_SOFT);
  tft.fillRoundRect(x0 + sel * segW, 165, max(segW, 10), 10, 5, COL_TITLE);
}

void drawSummary(const Dose &d) {
  char days[24], t[12], line[32];
  daysText(d.days, days);
  formatTime(d.hour, d.minute, t);
  tft.setTextColor(COL_TITLE);
  tft.setTextSize(strlen(days) <= 14 ? 3 : 2);
  tft.setCursor(14, 52);
  tft.print(days);
  tft.setTextColor(COL_TEXT);
  tft.setTextSize(2);
  snprintf(line, sizeof(line), "C%c  %s  x%u", d.wheel ? char('0' + d.wheel) : '?', t, d.qty);
  tft.setCursor(14, 86);
  tft.print(line);
}

void showMessage(const char *msg, bool toIdle) {
  screen = SCR_MESSAGE;
  sel = -1;
  messageToIdle = toIdle;
  tft.fillScreen(COL_BG);
  drawHeart(160, 78, 14, COL_HI);
  centerText(msg, 130, 3, COL_TITLE);
  messageUntil = millis() + 1500;
}

// SERVICE. Show this request's outcome and leave it on screen until acknowledged.
// A refused request must never display a previous tare's success.
static void drawMenuTareResult() {
  if (menuTareDrawn && (!menuTareAccepted || menuTareShown != HW::TareResult::Sampling))
    return;
  const auto result = menuTareAccepted ? HW::tareResult() : HW::TareResult::None;
  if (menuTareDrawn && menuTareShown == result)
    return;
  menuTareShown = result;
  menuTareDrawn = true;
  const bool sampling = result == HW::TareResult::Sampling;
  const bool recorded = result == HW::TareResult::Recorded;
  tft.fillRect(0, TITLE_H, 320, 175, COL_BG);
  centerText(sampling ? "Sampling..." : recorded ? "Zero recorded" : "Zero not recorded",
             73, 3, sampling || recorded ? COL_TITLE : COL_WARN);
  centerText(menuTareAccepted ? HW::tareMessage() : "Scale busy; tare did not start",
             126, 2, COL_TEXT);
  if (sampling)
    centerText("Keep the empty bowl still", 163, 2, COL_HINT);
  drawHint(sampling ? "BACK: return while sampling continues" : "SELECT or BACK: return to Menu");
}

// Menu entry service. Change the current page and initialize its choices, highlight and instructions.
void enterScreen(Screen s) {
  screen = s;
  sel = -1;
  listTop = 0;
  listY = 48;
  tft.fillScreen(COL_BG);

  switch (s) {
  case SCR_MAIN: {
    drawTitle(BEAM_DEMO_DEFAULT ? "Menu - inert demo" : "Menu");
    const char *items[] = {"Calibration",    "Add a dose",          "View schedule",
                           "Clear schedule", "Dispense now",        "Review missed alert",
                           "Zero empty bowl","Surprise",            "Arm empty bowl",
                           "Inert demo retries", "< Back to clock"};
    static_assert(sizeof(items) / sizeof(items[0]) == MAIN_ITEM_COUNT, "Menu labels and actions must agree");
    static_assert(MAIN_ITEM_COUNT <= MAX_DOSES + 1, "Menu must fit listBuf");
    const char *visible[MAIN_ITEM_COUNT];
    int n = 0;
    for (int id = 0; id < MAIN_ITEM_COUNT; ++id)
      if (!BEAM_DEMO_DEFAULT || (id != MAIN_ARM && id != MAIN_INERT_RETRIES)) visible[n++] = items[id];
    setList(visible, n);
    drawHint("Turn knob   SELECT: choose   BACK: return");
    break;
  }
  case SCR_SURPRISE:
    return; // The output service presents the photo without menu text.
  case SCR_WHEEL:
    drawTitle("Step 1 of 5: Canister");
    pickN = Link::CANISTER_COUNT;
    break;
  case SCR_MANUAL_WHEEL:
    drawTitle("Dispense: canister");
    pickN = Link::CANISTER_COUNT;
    break;
  case SCR_MANUAL_QTY:
    drawTitle("Dispense: quantity");
    pickN = MAX_PIECES_PER_DOSE;
    break;
  case SCR_MANUAL_CONFIRM: {
    drawTitle("Dispense now?");
    char summary[30];
    snprintf(summary, sizeof(summary), "Canister %u  x%u", manualWheel, manualQty);
    centerText(summary, 68, 2, COL_TEXT);
    if (BEAM_DEMO_DEFAULT) centerText("Inert pieces only. Beam counts drops.", 95, 1, COL_WARN);
    listY = 112;
    const char *items[] = {"Dispense", "Cancel"};
    setList(items, 2);
    drawHint(BEAM_DEMO_DEFAULT ? "Install empty bowl. Hands clear. Dispense starts now."
                              : "Empty bowl required. BACK: cancel");
    break;
  }
  case SCR_ARM_BOWL: {
    drawTitle("Arm next schedule?");
    centerText("Inspect the fixed bowl", 68, 2, COL_TEXT);
    centerText("Remove all items. Leave it installed.", 97, 1, COL_HINT);
    listY = 112;
    // Entering from Save or from Menu puts the knob in different positions.
    // In either case a repeated Select at the same position must cancel.
    armConfirmChoice = 1 - knobIndex(2, -1);
    const char *items[] = {armConfirmChoice == 0 ? "Bowl empty - arm" : "Cancel",
                           armConfirmChoice == 1 ? "Bowl empty - arm" : "Cancel"};
    setList(items, 2);
    drawHint("Can start at the due time. BACK: cancel");
    break;
  }
  case SCR_INERT_RETRIES: {
    drawTitle("Inert demo retries");
    centerText(inertDemoRetries ? "ON for this session" : "OFF", 62, 2, COL_TEXT);
    centerText("Supervise. Inert pieces only.", 88, 1, COL_WARN);
    centerText("Also applies to scheduled runs.", 101, 1, COL_WARN);
    listY = 120;
    // Entry is near the high end of the knob. A second tap in that position cancels.
    const char *items[] = {inertDemoRetries ? "Disable demo retries" : "Enable for inert pieces", "Cancel"};
    setList(items, 2);
    char timeHint[48];
    snprintf(timeHint, sizeof(timeHint), "%u tries max, %lu s timeout per item. BACK: cancel",
             unsigned(Link::MAX_DEMO_ATTEMPTS), (unsigned long)(Link::DEMO_PIECE_TIMEOUT_MS / 1000UL));
    drawHint(timeHint);
    break;
  }
  case SCR_TARE: {
    drawTitle("Zero empty bowl?");
    centerText("Remove all pills first", 66, 2, COL_TEXT);
    centerText("Keep the fixed bowl installed", 94, 1, COL_HINT);
    listY = 112;
    const char *items[] = {"Cancel", "Zero empty bowl"};
    setList(items, 2);
    drawHint("Only zero a known EMPTY bowl. BACK: cancel");
    break;
  }
  case SCR_TARE_RESULT:
    drawTitle("Empty bowl zero");
    menuTareDrawn = false;
    drawMenuTareResult();
    return; // This status screen has no knob choices.
  case SCR_DAYS: {
    drawTitle("Step 2 of 5: Days");
    const char *items[] = {"Next  >",   "Every day", "Weekdays", "Weekends", "Monday", "Tuesday",
                           "Wednesday", "Thursday",  "Friday",   "Saturday", "Sunday"};
    setList(items, 11);
    setDayChecks();
    drawHint("Press: tick a day    Then choose Next    BACK: return");
    break;
  }
  case SCR_HOUR:
    drawTitle("Step 3 of 5: Hour");
    pickN = 24;
    break;
  case SCR_MINUTE:
    drawTitle("Step 4 of 5: Minute");
    pickN = 60 / MINUTE_STEP;
    break;
  case SCR_QTY:
    drawTitle("Step 5 of 5: Pills");
    pickN = MAX_PIECES_PER_DOSE;
    break;

  case SCR_CONFIRM: {
    drawTitle(editIndex >= 0 ? "Save changes?" : "Save this dose?");
    drawSummary(draft);
    listY = 112;
    const char *items[] = {"Save", "Cancel"};
    setList(items, 2);
    drawHint(BEAM_DEMO_DEFAULT ? "Save to start automatically. Inert pieces only." : "Press: choose     BACK: return");
    break;
  }
  case SCR_VIEW: {
    drawTitle("Your schedule");
    strcpy(listBuf[0], "< Back");
    rowCheck[0] = -1;
    for (int i = 0; i < doseCount; i++) {
      doseLine(doses[i], listBuf[i + 1]);
      rowCheck[i + 1] = -1;
    }
    listCount = doseCount + 1;
    drawHint(doseCount ? "Pick a dose to edit, copy or delete     BACK: return"
                       : "No doses yet     BACK: return");
    break;
  }
  case SCR_DOSE: {
    drawTitle("This dose");
    drawSummary(doses[actionIndex]);
    listY = 112;
    const char *items[] = {"Edit", "Duplicate", "Delete"};
    setList(items, 3);
    drawHint(doses[actionIndex].wheel ? "Duplicate = copy it, then change days or time"
                                     : "Paused. Choose Edit to assign a canister.");
    break;
  }
  case SCR_DELETE: {
    drawTitle("Delete this dose?");
    drawSummary(doses[actionIndex]);
    listY = 112;
    const char *items[] = {"No, keep it", "Yes, delete"};
    setList(items, 2);
    drawHint("Press: choose     BACK: return");
    break;
  }
  case SCR_CLEAR: {
    drawTitle("Clear schedule?");
    char line[40];
    sprintf(line, "This deletes all %d doses.", doseCount);
    tft.setTextColor(COL_TEXT);
    tft.setTextSize(2);
    tft.setCursor(14, 70);
    tft.print(line);
    listY = 112;
    const char *items[] = {"No, keep them", "Yes, clear all"};
    setList(items, 2);
    drawHint("Press: choose     BACK: return");
    break;
  }
  default:
    break;
  }

  if (isPicker(s)) {
    sel = knobIndex(pickN, -1);
    centerText("Turn the knob", 62, 2, COL_HINT);
    drawHint("Press SELECT: next step     BACK: return");
    drawPickerValue();
  } else {
    rowsVisible = (LIST_BOTTOM - listY) / ROW_H;
    sel = knobIndex(listCount, -1);
    listTop = max(0, sel - rowsVisible + 1);
    drawListAll();
  }
}

void enterSettings() {
  // Leaving the armed clock to edit a schedule or handle hardware cancels the
  // previous inspection. Arm again after editing.
  if (inertDemoRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS) invalidateScheduledBowl();
  state = ST_SETTINGS;
  stateStartMs = millis();
  Serial.println("STATE 1: Setting schedule");
  enterScreen(SCR_MAIN);
}

// SERVICE: apply one Select event to the current menu screen.
void handleSelect() {
  if (sel < 0)
    return;
  switch (screen) {
  case SCR_MAIN: {
    // The two legacy setup entries are hidden in the beam-only menu.
    const int action = BEAM_DEMO_DEFAULT && sel == MAIN_ARM ? MAIN_CLOCK : sel;
    if (action == MAIN_CALIBRATION) {
      if (state != ST_SETTINGS || activeJob || batchCount || backHeld())
        break;
      if (pendingInspection) {
        enterAlarm("INSPECT BOWL");
        break;
      }
      openCalibration();  // Pauses schedules, stops the wheel, and accepts no motion on entry.
      Serial.println("Calibration opened from Menu. Schedules paused.");
    } else if (action == MAIN_ADD) {
      if (doseCount >= MAX_DOSES) {
        showMessage("Schedule full", false);
        break;
      }
      draft = {0, 8, 0, 1, 0};
      editIndex = -1;
      enterScreen(SCR_WHEEL);
    } else if (action == MAIN_VIEW)
      enterScreen(SCR_VIEW);
    else if (action == MAIN_CLEAR) {
      if (doseCount == 0)
        showMessage("Already empty", false);
      else
        enterScreen(SCR_CLEAR);
    } else if (action == MAIN_DISPENSE) {
      manualWheel = 1;
      manualQty = 1;
      enterScreen(SCR_MANUAL_WHEEL);
    } else if (action == MAIN_REVIEW) {
      if (scheduleNotice) {
        Serial.println(
            "USER acknowledged missed-schedule alert; no replacement dose is automatic.");
        if (prefs.putBool("missed", false) == 1) {
          scheduleNotice = false;
          clockWentBackward = false;
          showMessage("Alert cleared", false);
        } else
          showMessage("Storage error", false);
      } else
        showMessage("No missed alert", false);
    } else if (action == MAIN_ZERO)
      enterScreen(SCR_TARE);
    else if (action == MAIN_SURPRISE)
      enterScreen(SCR_SURPRISE);
    else if (action == MAIN_ARM)
      enterScreen(SCR_ARM_BOWL);
    else if (action == MAIN_INERT_RETRIES)
      enterScreen(SCR_INERT_RETRIES);
    else if (action == MAIN_CLOCK)
      enterIdle();
    break;
  }

  case SCR_INERT_RETRIES:
    if (sel == 0 && !activeJob && !pendingInspection && !batchCount && !backHeld() && state == ST_SETTINGS) {
      inertDemoRetries = !inertDemoRetries;
      invalidateScheduledBowl();
      Serial.println(inertDemoRetries ? "Supervised inert retries ON for this session." : "Inert retries OFF.");
    }
    enterScreen(SCR_MAIN);
    break;
  case SCR_WHEEL:
    draft.wheel = sel + 1;
    enterScreen(SCR_DAYS);
    break;
  case SCR_MANUAL_WHEEL:
    manualWheel = sel + 1;
    enterScreen(SCR_MANUAL_QTY);
    break;
  case SCR_MANUAL_QTY:
    manualQty = sel + 1;
    enterScreen(SCR_MANUAL_CONFIRM);
    break;
  case SCR_MANUAL_CONFIRM:
    if (sel == 0)
      startDispenseRoute(manualWheel, manualQty, true);
    else
      enterScreen(SCR_MAIN);
    break;
  case SCR_ARM_BOWL:
    if (sel != armConfirmChoice)
      enterScreen(SCR_MAIN);
    else if (inertDemoRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS &&
             (!HW::linkReady() || !HW::linkAlive()))
      showMessage("Motor link not idle", false);
    else if (armScheduledBowl())
      enterIdle();
    else if (!beamTestAllowsDispense() || !Beam::snapshot().ready)
      showMessage("Check outlet beam first", false);
    else
      showMessage("Check bowl or motor", false);
    break;
  case SCR_TARE:
    if (sel == 0)
      enterScreen(SCR_MAIN);
    else {
      menuTareAccepted = HW::tareEmpty();
      enterScreen(SCR_TARE_RESULT);
    }
    break;
  case SCR_DAYS:
    if (sel == 0) {
      if (draft.days == 0)
        drawHintColor("Tick at least one day first!", COL_WARN);
      else
        enterScreen(SCR_HOUR);
      break;
    }
    if (sel == 1)
      draft.days = (draft.days == EVERY_DAY) ? 0 : EVERY_DAY;
    else if (sel == 2)
      draft.days = (draft.days == WEEKDAYS) ? 0 : WEEKDAYS;
    else if (sel == 3)
      draft.days = (draft.days == WEEKENDS) ? 0 : WEEKENDS;
    else
      draft.days ^= (1 << (sel - 4));
    setDayChecks();
    drawListAll();
    break;

  case SCR_HOUR:
    draft.hour = sel;
    enterScreen(SCR_MINUTE);
    break;
  case SCR_MINUTE:
    draft.minute = sel * MINUTE_STEP;
    enterScreen(SCR_QTY);
    break;
  case SCR_QTY:
    draft.qty = sel + 1;
    enterScreen(SCR_CONFIRM);
    break;

  case SCR_CONFIRM: // "Select pressed (last field) / save schedule"
    if (sel == 0) {
      if (!validDose(draft, false)) {
        drawHintColor("Assign a canister and at least one day.", COL_WARN);
        break;
      }
      if (overlapsSchedule(draft, editIndex)) {
        drawHintColor("Same canister/time exists. Change time/days.", COL_WARN);
        break;
      }
      const bool editing = editIndex >= 0;
      Dose revised[MAX_DOSES];
      memcpy(revised, doses, sizeof(doses));
      int n = doseCount;
      if (editing)
        revised[editIndex] = draft;
      else if (n < MAX_DOSES)
        revised[n++] = draft;
      else {
        showMessage("Schedule full", false);
        break;
      }
      if (!saveSchedule(revised, n)) {
        showMessage("Storage error", false);
        break;
      }
      editIndex = -1;
      printSchedule();
      if (!BEAM_DEMO_DEFAULT && inertDemoRetries && !DisplaySettings::USE_SCALE_IN_INERT_TESTS)
        enterScreen(SCR_ARM_BOWL);
      else
        showMessage(editing ? "Updated!" : "Saved!", true);
    } else {
      editIndex = -1;
      showMessage("Cancelled", true);
    }
    break;

  case SCR_VIEW:
    if (sel == 0)
      enterScreen(SCR_MAIN);
    else {
      actionIndex = sel - 1;
      enterScreen(SCR_DOSE);
    }
    break;

  case SCR_DOSE:
    if (sel == 0) {
      draft = doses[actionIndex];
      editIndex = actionIndex;
      enterScreen(SCR_WHEEL);
    } else if (sel == 1) {
      if (doseCount >= MAX_DOSES) {
        showMessage("Schedule full", false);
        break;
      }
      draft = doses[actionIndex];
      editIndex = -1;
      enterScreen(SCR_WHEEL);
    } else
      enterScreen(SCR_DELETE);
    break;

  case SCR_DELETE:
    if (sel == 1) {
      Dose revised[MAX_DOSES];
      memcpy(revised, doses, sizeof(doses));
      for (int i = actionIndex; i < doseCount - 1; i++)
        revised[i] = revised[i + 1];
      if (!saveSchedule(revised, doseCount - 1)) {
        showMessage("Storage error", false);
        break;
      }
      printSchedule();
      showMessage("Deleted", false);
    } else
      enterScreen(SCR_DOSE);
    break;

  case SCR_CLEAR:
    if (sel == 1) {
      if (saveSchedule(doses, 0)) {
        printSchedule();
        showMessage("Cleared", false);
      } else
        showMessage("Storage error", false);
    } else
      enterScreen(SCR_MAIN);
    break;

  default:
    break;
  }
}

// "Back pressed / discard edits"
// SERVICE: apply one Back event to the current menu screen.
void handleBack() {
  switch (screen) {
  case SCR_MAIN:
    enterIdle();
    break;
  case SCR_HOUR:
    enterScreen(SCR_DAYS);
    break;
  case SCR_MINUTE:
    enterScreen(SCR_HOUR);
    break;
  case SCR_QTY:
    enterScreen(SCR_MINUTE);
    break;
  case SCR_CONFIRM:
    enterScreen(SCR_QTY);
    break;
  case SCR_DOSE:
    enterScreen(SCR_VIEW);
    break;
  case SCR_DELETE:
    enterScreen(SCR_DOSE);
    break;
  case SCR_DAYS:
    enterScreen(SCR_WHEEL);
    break;
  case SCR_WHEEL:
    editIndex = -1;
    enterScreen(SCR_MAIN);
    break;
  case SCR_MANUAL_WHEEL:
    enterScreen(SCR_MAIN);
    break;
  case SCR_MANUAL_QTY:
    enterScreen(SCR_MANUAL_WHEEL);
    break;
  case SCR_MANUAL_CONFIRM:
    enterScreen(SCR_MANUAL_QTY);
    break;
  default:
    enterScreen(SCR_MAIN);
    break;
  }
}

// Settings handler: refresh changed menu items, then dispatch a short press to handleSelect()
// or a Back/long press to handleBack(). These services choose the destination page or action.
void settingsLoop(BtnEvent e) {
  if (screen == SCR_SURPRISE) {
    if (e == BTN_SHORT || e == BTN_LONG) enterScreen(SCR_MAIN);
    return;
  }
  if (screen == SCR_TARE_RESULT) {
    const bool wasSampling = menuTareShown == HW::TareResult::Sampling;
    drawMenuTareResult();
    // A press during sampling cannot dismiss a result just as it arrives.
    if (e == BTN_LONG || (e == BTN_SHORT && !wasSampling && menuTareShown != HW::TareResult::Sampling))
      enterScreen(SCR_MAIN);
    return;
  }
  if (screen == SCR_MESSAGE) {
    if (int32_t(millis() - messageUntil) >= 0) {
      if (messageToIdle)
        enterIdle();
      else
        enterScreen(SCR_MAIN);
    }
    return;
  }
  if (millis() - lastKnobMs < 30 && e == BTN_NONE)
    return;
  lastKnobMs = millis();
  int n = isPicker(screen) ? pickN : listCount;
  int k = knobIndex(n, sel);
  if (k != sel) {
    if (isPicker(screen)) {
      sel = k;
      drawPickerValue();
    } else
      moveListSelection(k);
  }
  if (e == BTN_SHORT)
    handleSelect();
  else if (e == BTN_LONG)
    handleBack();
}

// DispenseCycle.ino contains these state handlers.
void dispensingLoop(BtnEvent event);
void checkingLoop(BtnEvent event);
void weighingLoop(BtnEvent event);
void waitingLoop(BtnEvent event);
void alarmLoop(BtnEvent event);

void drawCalibrationBeam(const Beam::Snapshot &beam);

// Send the newest raw totals after the regular report when USB has room.
// No serial output runs in the interrupt and neither report waits for USB.
static char rawBeamLine[80];
static size_t rawBeamBytes = 0;
static void queueRawBeamReport(const Beam::Snapshot &s, uint32_t now) {
  static bool seen = false;
  static uint32_t prevCount = 0, previousMs = 0;
  if (seen && s.rawPulses == prevCount && now - previousMs < 2000)
    return;
  const int n = snprintf(rawBeamLine, sizeof(rawBeamLine), "BEAM RAW pulses=%lu short=%lu last_us=%lu\n",
      (unsigned long)s.rawPulses, (unsigned long)s.shortPulses, (unsigned long)s.lastPulseUs);
  rawBeamBytes = n > 0 && size_t(n) < sizeof(rawBeamLine) ? size_t(n) : 0;
  seen = true;
  prevCount = s.rawPulses;
  previousMs = now;
}
static void flushRawBeamReport() {
  if (rawBeamBytes && Serial.availableForWrite() >= int(rawBeamBytes)) {
    Serial.write((const uint8_t *)rawBeamLine, rawBeamBytes);
    rawBeamBytes = 0;
  }
}

// SERVICE. Report the existing beam counters to USB and the Calibration screen after the
// state machine. It never arms the beam check or sends anything to the motor.
void serviceLiveBeamMonitor() {
  static bool published = false;
  static Beam::Snapshot last{};
  static uint32_t lastCheckMs = 0;
  const uint32_t now = millis();
  if (now - lastCheckMs < BEAM_LIVE_UPDATE_MS) {
    flushRawBeamReport();
    return;
  }
  lastCheckMs = now;
  const Beam::Snapshot s = Beam::snapshot();
  queueRawBeamReport(s, now);
  if (inCalibration && !calibrationDose && state == ST_IDLE)
    drawCalibrationBeam(s);

  // A quick crossing can finish between two reads. The interrupt counters keep
  // it visible. Deltas are relative to the last line actually sent over USB.
  char line[108];
  const int n = snprintf(line, sizeof(line),
      "BEAM LIVE %s | passages=%lu (+%lu) | glitches=%lu (+%lu)\n",
      s.clear ? "CLEAR" : s.stuck ? "BLOCKED (held)" : "BLOCKED",
      (unsigned long)s.passages, (unsigned long)(published ? s.passages - last.passages : 0),
      (unsigned long)s.glitches, (unsigned long)(published ? s.glitches - last.glitches : 0));
  if (n <= 0 || size_t(n) >= sizeof(line) || Serial.availableForWrite() < n)
    return;
  Serial.write((const uint8_t *)line, size_t(n));
  last = s;
  published = true;
  flushRawBeamReport();
}

// Initialize the original HUZZAH32 using the same printed display and control pin labels.
// Startup service: recover saved schedules, register beam capture and start the hardware services.
// Starting in Calibration avoids automatically resuming motion when the board is powered up.
void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_SELECT, INPUT_PULLUP);
  pinMode(PIN_BACK, INPUT_PULLUP);
  selBtn.lastRead = selBtn.stable = digitalRead(PIN_SELECT);
  selBtn.changed = millis();
  backBtn.lastRead = backBtn.stable = digitalRead(PIN_BACK);
  backBtn.changed = millis();
  storageReady = prefs.begin("pills2", false);
  if (storageReady)
    loadSchedule();
  printSchedule();
  Beam::begin();
  HW::begin();
  PickupPhone::begin();
  // Write-only SPI on the existing TFT wires. GPIO19 (MI) stays available for SELECT.
  SPI.begin(TFT_CLK, -1, TFT_MOSI, -1);
  panel.begin(8000000);
  panel.setRotation(1);
  tft.setTextWrap(false);
  openCalibration();
  tft.present();
  Serial.println("HUZZAH32 calibration ready. Schedules paused. Send HELP.");
}

// Foreground control loop (Lab 8). Each pass refreshes inputs, classifies button events and gives
// Back priority before offering a due schedule to serviceSchedule(). The active state chooses its
// handler below. Each handler checks the relevant events and applies its transition or output.
// This is the application state machine. The wheel feedback control loop runs on the USB-C board.
void loop() {
  HW::poll();
  BtnEvent e = updateButton(selBtn);
  if (updateButton(backBtn, true) == BTN_LONG)
    e = BTN_LONG;
  const bool stopRequested = e == BTN_LONG || backHeld();
  serviceDemoArm(stopRequested);
  if (stopRequested && e == BTN_SHORT)
    e = BTN_NONE; // A Select release cannot override a held or bouncing Back contact.

  if (inCalibration && !calibrationDose) {
    calibrationLoop(e);
  } else if (calibrationDose && state == ST_IDLE) {
    if (stopRequested) {
      calibrationDose = false;
      benchStop("Dispense cancelled before motion");
    } else {
      startDispense(1, calibrationQty);
    }
  } else {
    if (!inCalibration) {
      ScheduleEvent scheduled;
      if (checkSchedule(scheduled)) {
        const State before = state;
        serviceSchedule(scheduled, stopRequested);
        if (state != before)
          e = BTN_NONE; // A button event from the old state cannot acknowledge a new alarm.
      }
    }

    // Each case checks the events for its state and invokes the corresponding services.
    // Examples: a settled move leads from DISPENSING to CHECKING. Confirmed crossings then lead to
    // another move, a canister handoff, pickup, or an inspection alarm. See DispenseCycle.ino.
    switch (state) {
    case ST_IDLE:
      idleLoop(e, stopRequested);
      break;
    case ST_SETTINGS:
      settingsLoop(e);
      break;
    case ST_BOWL_READY:
      bowlReadyLoop(stopRequested ? BTN_LONG : e);
      break;
    case ST_GROUP_HANDOFF:
      groupHandoffLoop(stopRequested);
      break;
    case ST_DISPENSING:
      dispensingLoop(stopRequested ? BTN_LONG : e);
      break;
    case ST_CHECKING:
      checkingLoop(stopRequested ? BTN_LONG : e);
      break;
    case ST_WEIGHING:
      weighingLoop(stopRequested ? BTN_LONG : e);
      break;
    case ST_WAITING:
      waitingLoop(stopRequested ? BTN_LONG : e);
      break;
    case ST_ALARM:
      alarmLoop(e);
      break;
    }
  }

  // Output services run after state decisions. Beam edge capture continues between these readouts.
  servicePickupReminder();
  serviceLiveBeamMonitor();
  if (state == ST_SETTINGS && screen == SCR_SURPRISE)
    tft.presentPhoto(SurprisePhoto::pixels, SurprisePhoto::palette);
  else
    tft.present();
  delay(1);
}
