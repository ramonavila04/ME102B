#include "PickupPhone.h"

#if defined(ARDUINO_ARCH_ESP32)
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <cJSON.h>
#include <mbedtls/platform_util.h>
#include <time.h>

// The core provides Mozilla's CA bundle in flash. No cloud credentials live in source.
extern const uint8_t bundleStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t bundleEnd[] asm("_binary_x509_crt_bundle_end");

namespace PickupPhone {
namespace {
struct Settings {
  char ssid[33];
  char password[64];
  char app[31];
  char user[31];
};

struct Job {
  uint32_t id;
  uint8_t count;
  bool goodScale;
  bool test;
};

enum class Result { Accepted, BeforeSendFailure, Rejected, Unknown };
constexpr uint32_t wifiWaitMs = 12000;
constexpr uint32_t networkTimeoutMs = 4500;
constexpr unsigned maxAttempts = 3;
constexpr char providerHost[] = "api.pushover.net";
portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
Settings saved{}, edit{};
Job job{};
State state = State::Unconfigured;
bool configured = false, editing = false;
TaskHandle_t worker = nullptr;

bool isKey(const char *s) {
  for (unsigned i = 0; i < 30; ++i) {
    char c = s[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
  }
  return s[30] == '\0';
}

bool valid(const Settings &s) {
  size_t ssidLen = strnlen(s.ssid, sizeof(s.ssid));
  size_t passLen = strnlen(s.password, sizeof(s.password));
  return ssidLen && ssidLen < sizeof(s.ssid) && passLen >= 8 && passLen < sizeof(s.password)
      && isKey(s.app) && isKey(s.user);
}

bool activeState(State value) { return value == State::Queued || value == State::Sending; }

bool isCurrent(uint32_t id) {
  portENTER_CRITICAL(&guard);
  bool match = job.id == id && activeState(state);
  portEXIT_CRITICAL(&guard);
  return match;
}

void setState(uint32_t id, State next) {
  portENTER_CRITICAL(&guard);
  if (job.id == id) state = next;
  portEXIT_CRITICAL(&guard);
}

// This Arduino core verifies chains and hostnames, but omits mbedTLS's date check.
// The dispenser RTC stores local wall time. Check a ±14-hour UTC window on the peer
// chain without touching the system clock or the scheduler's time zone.
time_t certEpoch(const mbedtls_x509_time &t) {
  tm utc{};
  utc.tm_year = t.year - 1900;
  utc.tm_mon = t.mon - 1;
  utc.tm_mday = t.day;
  utc.tm_hour = t.hour;
  utc.tm_min = t.min;
  utc.tm_sec = t.sec;
  return mktime(&utc); // Hardware::begin sets process TZ to UTC0.
}

bool datesValid(const mbedtls_x509_crt *cert) {
  const time_t now = time(nullptr);
  constexpr time_t margin = 14 * 3600;
  if (!cert || now < 1704067200) return false; // An unset RTC cannot establish validity.
  for (; cert; cert = cert->next) {
    const time_t from = certEpoch(cert->valid_from), to = certEpoch(cert->valid_to);
    if (from < 0 || to < 0 || now - margin < from || now + margin > to) return false;
  }
  return true;
}

class ProviderConnection final : public NetworkClientSecure {
public:
  explicit ProviderConnection(uint32_t id) : generation(id) {
    setCACertBundle(bundleStart, uintptr_t(bundleEnd) - uintptr_t(bundleStart));
    setHandshakeTimeout(5);
  }

  int connect(const char *host, uint16_t port, int32_t timeout) override {
    if (strcmp(host, providerHost) != 0 || !isCurrent(generation)) return 0;
    if (!NetworkClientSecure::connect(host, port, timeout)) return 0;
    if (!datesValid(getPeerCertificate()) || !isCurrent(generation)) {
      stop();
      return 0;
    }
    return 1;
  }

  size_t write(const uint8_t *data, size_t length) override {
    if (!isCurrent(generation)) return 0;
    // A transport failure after this point can have an indeterminate outcome.
    startedRequest = true;
    return NetworkClientSecure::write(data, length);
  }

  bool startedRequest = false;
private:
  uint32_t generation;
};

// Pushover's successful response is a small JSON object. This sink also bounds
// chunked and connection-close responses, which have no initial Content-Length.
class ReplyBuffer final : public Stream {
public:
  char text[512]{};
  size_t write(uint8_t value) override { return write(&value, 1); }
  size_t write(const uint8_t *data, size_t size) override {
    if (size > sizeof(text) - 1 - used) return 0;
    memcpy(text + used, data, size);
    used += size;
    text[used] = '\0';
    return size;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
private:
  size_t used = 0;
};

Result post(const Job &request, const Settings &settings) {
  ProviderConnection tls(request.id);
  HTTPClient http;
  http.setConnectTimeout(networkTimeoutMs);
  http.setTimeout(networkTimeoutMs);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  http.useHTTP10(true);
  if (!http.begin(tls, "https://api.pushover.net/1/messages.json")) return Result::BeforeSendFailure;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  char message[240];
  if (request.test) {
    snprintf(message, sizeof(message), "This+is+a+phone+notification+test+from+your+dispenser.");
  } else {
    snprintf(message, sizeof(message),
             "%u+pieces+were+detected.+%s+Please+check+the+bowl.",
             unsigned(request.count), request.goodScale
                 ? "No+sustained+weight+decrease+was+observed+within+10+minutes."
                 : "Pickup+could+not+be+verified+within+10+minutes.");
  }
  char form[400];
  const int length = snprintf(form, sizeof(form), "token=%s&user=%s&title=Dispenser&message=%s",
                              settings.app, settings.user, message);
  const int code = http.POST(reinterpret_cast<uint8_t *>(form), length);
  mbedtls_platform_zeroize(form, sizeof(form));
  Result result = tls.startedRequest ? Result::Unknown : Result::BeforeSendFailure;
  if (code >= 400 && code < 500) result = Result::Rejected;
  if (code == 200) {
    ReplyBuffer reply;
    if (http.getSize() < static_cast<int>(sizeof(reply.text)) && http.writeToStream(&reply) > 0) {
      cJSON *json = cJSON_Parse(reply.text);
      const cJSON *flag = cJSON_GetObjectItemCaseSensitive(json, "status");
      if (cJSON_IsNumber(flag) && flag->valuedouble == 1) result = Result::Accepted;
      cJSON_Delete(json);
    }
  }
  http.end();
  return result;
}

// Cancellation is checked while waiting, immediately after the TLS handshake, and
// before sending each request buffer. An already-submitted POST cannot be recalled.
bool waitWhileCurrent(uint32_t id, uint32_t duration, bool stopWhenConnected = false) {
  const uint32_t start = millis();
  while (isCurrent(id) && millis() - start < duration) {
    if (stopWhenConnected && WiFi.status() == WL_CONNECTED) break;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  return isCurrent(id);
}

void runWorker(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    portENTER_CRITICAL(&guard);
    const bool pending = state == State::Queued;
    const Job request = job;
    Settings settings = saved;
    if (pending) state = State::Sending;
    portEXIT_CRITICAL(&guard);
    if (pending) {
      WiFi.persistent(false); // Only the explicit USB provisioning stores the credentials.
      WiFi.mode(WIFI_STA);
      WiFi.setAutoReconnect(false);
      Result result = Result::BeforeSendFailure;
      for (unsigned attempt = 0; attempt < maxAttempts && isCurrent(request.id); ++attempt) {
        if (attempt && !waitWhileCurrent(request.id, attempt * 15000UL)) break;
        if (WiFi.status() != WL_CONNECTED) {
          WiFi.begin(settings.ssid, settings.password);
          if (!waitWhileCurrent(request.id, wifiWaitMs, true)) break;
        }
        if (WiFi.status() == WL_CONNECTED) result = post(request, settings);
        // Retry only when no HTTP bytes could have reached the provider. Its API has no
        // client idempotency key, so a lost response cannot safely be replayed.
        if (result != Result::BeforeSendFailure) break;
      }
      WiFi.disconnect(true);
      if (isCurrent(request.id)) {
        State outcome = State::Failed;
        if (result == Result::Accepted) outcome = State::Accepted;
        if (result == Result::Unknown) outcome = State::Uncertain;
        setState(request.id, outcome);
      }
    }
    mbedtls_platform_zeroize(&settings, sizeof(settings));
  }
}

bool enqueue(uint8_t count, bool goodScale, bool test) {
  // Called only from the display loop. A real reminder takes precedence over a locally
  // initiated test, and a test never replaces a real reminder already in progress.
  if (!configured) return false;
  if (!worker && xTaskCreatePinnedToCore(runWorker, "pickup-push", 8192, nullptr, 1, &worker, 0) != pdPASS) {
    setState(job.id, State::Failed);
    return false;
  }
  portENTER_CRITICAL(&guard);
  bool accepted = !activeState(state) || (!test && job.test);
  if (accepted) {
    job = {job.id + 1, count, goodScale, test};
    state = State::Queued;
  }
  portEXIT_CRITICAL(&guard);
  if (accepted) xTaskNotifyGive(worker);
  return accepted;
}

const char *stateName(State s) {
  switch (s) {
    case State::Unconfigured: return "unconfigured";
    case State::Idle: return "idle";
    case State::Queued: return "queued";
    case State::Sending: return "sending";
    case State::Accepted: return "accepted";
    case State::Failed: return "failed";
    case State::Uncertain: return "uncertain";
  }
  return "failed";
}

void replaceConfig(const Settings &settings, bool enable) {
  portENTER_CRITICAL(&guard);
  ++job.id; // Expire any pending network work for the old recipient.
  saved = settings;
  configured = enable;
  state = enable ? State::Idle : State::Unconfigured;
  portEXIT_CRITICAL(&guard);
}

bool store(bool forget) {
  Preferences prefs;
  if (!prefs.begin("pickup-phone", false)) return false;
  bool ok = forget ? prefs.clear() : prefs.putBytes("cfg1", &edit, sizeof(edit)) == sizeof(edit);
  prefs.end();
  return ok;
}

void discardEdit() {
  mbedtls_platform_zeroize(&edit, sizeof(edit));
  editing = false;
}
} // namespace

void begin() {
  Preferences prefs;
  Settings settings{};
  if (prefs.begin("pickup-phone", false)) {
    if (prefs.isKey("cfg1") && prefs.getBytesLength("cfg1") == sizeof(settings))
      prefs.getBytes("cfg1", &settings, sizeof(settings));
    prefs.end();
  }
  replaceConfig(settings, valid(settings));
  mbedtls_platform_zeroize(&settings, sizeof(settings));
}

void queue(uint8_t count, bool available) {
  if (count >= 3) enqueue(count, available, false);
}

void cancel() {
  portENTER_CRITICAL(&guard);
  if (activeState(state) && !job.test) {
    ++job.id;
    state = State::Idle;
  }
  portEXIT_CRITICAL(&guard);
}

State status() {
  portENTER_CRITICAL(&guard);
  State value = state;
  portEXIT_CRITICAL(&guard);
  return value;
}

bool handleSetupCommand(const char *line) {
  if (strncmp(line, "PHONE ", 6)) return false;
  const char *cmd = line + 6;
  const char *answer = "PHONE ERROR unknown command";
  if (!strcmp(cmd, "STATUS")) {
    Serial.printf("PHONE STATUS %s\n", stateName(status()));
    return true;
  } else if (!strcmp(cmd, "TEST")) {
    answer = enqueue(0, false, true) ? "PHONE OK queued" : "PHONE ERROR unavailable or busy";
  } else if (!strcmp(cmd, "BEGIN")) {
    discardEdit();
    editing = true;
    answer = "PHONE OK";
  } else if (!strcmp(cmd, "ABORT")) {
    discardEdit();
    answer = "PHONE OK";
  } else if (!strcmp(cmd, "FORGET")) {
    if (store(true)) {
      discardEdit();
      replaceConfig(edit, false);
      answer = "PHONE OK";
    } else answer = "PHONE ERROR storage";
  } else if (!editing) {
    answer = "PHONE ERROR begin setup first";
  } else if (!strcmp(cmd, "SAVE")) {
    if (!valid(edit)) answer = "PHONE ERROR incomplete or invalid fields";
    else if (!store(false)) answer = "PHONE ERROR storage";
    else {
      replaceConfig(edit, true);
      discardEdit();
      answer = "PHONE OK";
    }
  } else {
    struct Field { const char *name; char *value; size_t capacity; };
    Field fields[] = {{"SSID ", edit.ssid, sizeof(edit.ssid)}, {"PASS ", edit.password, sizeof(edit.password)},
                      {"APP ", edit.app, sizeof(edit.app)}, {"USER ", edit.user, sizeof(edit.user)}};
    for (const Field &field : fields) {
      size_t prefix = strlen(field.name);
      if (strncmp(cmd, field.name, prefix)) continue;
      const char *value = cmd + prefix;
      if (strlen(value) < field.capacity) {
        strcpy(field.value, value);
        answer = "PHONE OK";
      } else answer = "PHONE ERROR field too long";
      break;
    }
  }
  Serial.println(answer);
  return true;
}
} // namespace PickupPhone
#endif
