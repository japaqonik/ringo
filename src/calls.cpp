#include "calls.h"

#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <WiFiUdp.h>
#include <sip_client.h>

#include "config.h"
#include "net.h"
#include "output.h"
#include "storage.h"

namespace {

constexpr uint16_t kLocalPort = 5060;
constexpr int kMaxPacket = 4096;
constexpr int kMaxPacketsPerLoop = 20;
constexpr uint32_t kDnsTimeoutMs = 3000;
constexpr uint32_t kDnsRetryMs = 30000;
constexpr size_t kMaxRecords = 20;
constexpr char kLogPath[] = "/calls.json";
constexpr char kLogTempPath[] = "/calls.tmp";
// Lets the pulse start and the SIP reply leave first. Shorter than the delay before a restart.
constexpr uint32_t kLogSaveDelayMs = 500;

WiFiUDP udp;
IPAddress server;
IPAddress localIp;
bool running = false;
bool stopped = false;
bool dnsFailed = false;
uint32_t dnsFailedAt = 0;

bool anyCaller = false;
uint32_t anyCallerFrom = 0;
uint32_t anyCallerMs = 0;
std::deque<calls::Record> records;
bool logChanged = false;
uint32_t logChangedAt = 0;

bool saveLog() {
  JsonDocument doc;
  JsonArray list = doc.to<JsonArray>();
  for (const calls::Record& record : records) {
    JsonObject item = list.add<JsonObject>();
    item["time"] = record.time;
    item["number"] = record.number;
    item["result"] = record.result;
  }
  File file = LittleFS.open(kLogTempPath, "w");
  if (!file) return false;
  const bool ok = !doc.overflowed() && serializeJson(doc, file) == measureJson(doc);
  file.close();
  return ok && LittleFS.rename(kLogTempPath, kLogPath);
}

access::Decision decide(const std::string& number) {
  return access::decide(storage::entries(), number, net::today().c_str(),
                        calls::anyCallerSecondsLeft() > 0);
}

void record(const std::string& number, const char* result) {
  const std::string normalized = access::normalize(number);
  calls::addRecord((normalized.empty() ? number : normalized).c_str(), result);
}

class CallHandler : public sip::Handler {
 public:
  void send(const std::string& packet, uint16_t port) override {
    if (!udp.beginPacket(server, port)) return;
    udp.write(reinterpret_cast<const uint8_t*>(packet.data()), packet.size());
    udp.endPacket();
  }

  uint32_t random() override { return ESP.random(); }

  bool screen(const std::string& number) override {
    if (config::get("admin_hash").isEmpty()) {
      record(number, "setup_required");
      return false;
    }
    const access::Decision decision = decide(number);
    if (access::permits(decision)) {
      // Some providers call again a few seconds after a rejection.
      if (output::locked()) {
        record(number, output::name(output::Result::Locked));
        return false;
      }
      Serial.printf("[sip] ringing: %s\n", number.c_str());
      return true;
    }
    record(number, access::name(decision));
    return false;
  }

  void ringElapsed(const std::string& number) override {
    // Decide again: the entry may have been removed while ringing.
    const access::Decision decision = decide(number);
    if (!access::permits(decision)) return record(number, access::name(decision));
    const output::Result result = output::trigger();
    if (decision == access::Decision::AnyCaller && result == output::Result::Triggered) {
      // Tell apart the calls that only the any-caller mode let through.
      const bool expired = access::decide(storage::entries(), number, net::today().c_str(),
                                          false) == access::Decision::Expired;
      return record(number, expired ? "any_caller_expired" : "any_caller");
    }
    record(number, output::name(result));
  }

  void cancelled(const std::string& number) override { record(number, "cancelled"); }
};

CallHandler handler;
sip::Client client(handler);

bool configured() {
  return !config::get("sip_server").isEmpty() && !config::get("sip_user").isEmpty();
}

sip::EndMode endMode() {
  const String mode = config::get("end_mode");
  if (mode == "480") return sip::EndMode::Unavailable480;
  if (mode == "486") return sip::EndMode::Busy486;
  if (mode == "answer") return sip::EndMode::AnswerAndHangUp;
  return sip::EndMode::Decline603;
}

// Looks the server up again each time: its address may have changed.
void registerWithServer() {
  IPAddress resolved;
  dnsFailed = !WiFi.hostByName(config::get("sip_server").c_str(), resolved, kDnsTimeoutMs);
  if (dnsFailed) {
    dnsFailedAt = millis();
    Serial.println("[sip] server name not found");
    return;
  }
  server = resolved;
  client.registerNow(server.toString().c_str(), millis());
}

void start() {
  localIp = WiFi.localIP();
  sip::Settings settings;
  settings.server = config::get("sip_server").c_str();
  settings.port = config::getNumber("sip_port");
  settings.user = config::get("sip_user").c_str();
  settings.password = config::get("sip_pass").c_str();
  settings.localIp = localIp.toString().c_str();
  settings.localPort = kLocalPort;
  settings.minRingMs = config::getNumber("ring_ms");
  settings.endMode = endMode();
  udp.begin(kLocalPort);
  client.configure(settings);
  running = true;
  registerWithServer();
}

void end() {
  if (!running) return;
  running = false;
  dnsFailed = false;
  client.stop();
  udp.stop();
}

void logStateChange() {
  static String last;
  const String current = String(calls::state()) + " " + calls::error();
  if (current == last) return;
  last = current;
  Serial.printf("[sip] %s\n", current.c_str());
}

}  // namespace

namespace calls {

void begin() {
  File file = LittleFS.open(kLogPath, "r");
  if (!file) return;
  JsonDocument doc;
  const bool ok = !deserializeJson(doc, file);
  file.close();
  if (!ok) {
    Serial.println("[calls] log unreadable");
    return;
  }
  for (JsonObject item : doc.as<JsonArray>()) {
    if (records.size() >= kMaxRecords) break;
    records.push_back({item["time"] | 0U, item["number"] | "", item["result"] | ""});
  }
}

void loop() {
  if (logChanged && millis() - logChangedAt > kLogSaveDelayMs) {
    logChanged = false;
    if (!saveLog()) Serial.println("[calls] log not saved");
  }
  if (stopped || !net::online() || !configured()) {
    end();
    logStateChange();
    return;
  }
  if (running && localIp != WiFi.localIP()) end();
  if (!running) start();

  // Read everything that arrived before tick(): a waiting CANCEL must win.
  int packets = 0;
  int size;
  while (packets < kMaxPacketsPerLoop && (size = udp.parsePacket()) > 0) {
    ++packets;
    if (size > kMaxPacket || udp.remoteIP() != server) continue;
    std::string packet(size, '\0');
    const int read = udp.read(&packet[0], size);
    if (read <= 0) continue;
    packet.resize(read);
    client.receive(packet, udp.remoteIP().toString().c_str(), udp.remotePort(), millis());
  }
  if (packets < kMaxPacketsPerLoop) client.tick(millis());

  if (dnsFailed ? millis() - dnsFailedAt > kDnsRetryMs : client.retryDue(millis())) {
    registerWithServer();
  }
  logStateChange();
}

void restart() {
  end();
  stopped = false;
}

void stop() {
  end();
  stopped = true;
}

void setAnyCaller(uint32_t minutes) {
  anyCaller = minutes > 0;
  anyCallerFrom = millis();
  anyCallerMs = minutes * 60000;
}

uint32_t anyCallerSecondsLeft() {
  if (!anyCaller) return 0;
  const uint32_t elapsed = millis() - anyCallerFrom;
  if (elapsed >= anyCallerMs) {
    anyCaller = false;
    return 0;
  }
  return (anyCallerMs - elapsed + 999) / 1000;
}

const char* state() {
  if (!configured()) return "not_configured";
  if (!running) return "offline";
  if (dnsFailed) return "failed";
  switch (client.state()) {
    case sip::State::Registered: return "registered";
    case sip::State::Failed: return "failed";
    default: return "registering";
  }
}

String error() {
  if (!running) return "";
  return dnsFailed ? "dns_failed" : client.error().c_str();
}

const std::deque<Record>& log() { return records; }

void addRecord(const String& number, const char* result) {
  Serial.printf("[call] %s: %s\n", number.isEmpty() ? "(hidden)" : number.c_str(), result);
  if (records.size() >= kMaxRecords) records.pop_back();
  records.push_front({net::now(), number, result});
  if (!logChanged) logChangedAt = millis();
  logChanged = true;
}

bool clearLog() {
  records.clear();
  logChanged = false;
  return !LittleFS.exists(kLogPath) || LittleFS.remove(kLogPath);
}

}  // namespace calls
