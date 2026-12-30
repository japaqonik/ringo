#include "web.h"

#include <ArduinoJson.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <Updater.h>
#include <bearssl/bearssl_hash.h>
#include <bearssl/bearssl_hmac.h>
#include <devices.h>
#include <firmware_version.h>

#include <functional>

#include "calls.h"
#include "config.h"
#include "net.h"
#include "output.h"
#include "storage.h"
#include "strings_en.h"
#include "strings_pl.h"
#include "web_pages.h"

namespace {

constexpr uint32_t kSessionIdleMs = 30 * 60 * 1000;
constexpr uint32_t kRememberSeconds = 30UL * 24 * 60 * 60;
constexpr size_t kMaxRemembered = 5;
constexpr uint32_t kThrottleMs = 60 * 1000;
constexpr int kMaxFailures = 5;
constexpr size_t kMinPassword = 10;
constexpr size_t kMaxPassword = 100;
constexpr int kHashRounds = 1000;
constexpr long kMaxAnyCallerMinutes = 24 * 60;

struct Session {
  String token;  // Empty means free
  uint32_t usedAt = 0;
};

ESP8266WebServer server(80);
Session sessions[3];
int failures = 0;
uint32_t failedAt = 0;
bool rebootNeeded = false;
bool restartPending = false;
uint32_t restartFrom = 0;
bool uploadAllowed = false;
const char* uploadError = nullptr;

// --- Helpers ---

String toHex(const uint8_t* data, size_t length) {
  static const char kHex[] = "0123456789abcdef";
  String text;
  for (size_t i = 0; i < length; ++i) {
    text += kHex[data[i] >> 4];
    text += kHex[data[i] & 15];
  }
  return text;
}

String randomHex() {
  uint8_t data[16];
  for (uint8_t& byte : data) byte = ESP.random() & 0xff;
  return toHex(data, sizeof(data));
}

// Compares in constant time, so timing reveals nothing about the secret.
bool sameText(const String& a, const String& b) {
  if (a.length() != b.length()) return false;
  uint8_t difference = 0;
  for (size_t i = 0; i < a.length(); ++i) difference |= a[i] ^ b[i];
  return difference == 0;
}

// PBKDF2-HMAC-SHA256, first block.
String hashPassword(const String& password, const String& salt) {
  br_hmac_key_context key;
  br_hmac_key_init(&key, &br_sha256_vtable, password.c_str(), password.length());
  uint8_t block[br_sha256_SIZE];
  uint8_t result[br_sha256_SIZE];
  br_hmac_context hmac;
  br_hmac_init(&hmac, &key, 0);
  br_hmac_update(&hmac, salt.c_str(), salt.length());
  br_hmac_update(&hmac, "\0\0\0\1", 4);
  br_hmac_out(&hmac, block);
  memcpy(result, block, sizeof(result));
  for (int round = 1; round < kHashRounds; ++round) {
    br_hmac_init(&hmac, &key, 0);
    br_hmac_update(&hmac, block, sizeof(block));
    br_hmac_out(&hmac, block);
    for (size_t i = 0; i < sizeof(result); ++i) result[i] ^= block[i];
    if (round % 50 == 0) yield();
  }
  return toHex(result, sizeof(result));
}

bool hasPassword() { return !config::get("admin_hash").isEmpty(); }

bool savePassword(const String& password) {
  const String salt = randomHex();
  // A new password also signs out every remembered device.
  return config::set(
      {{"admin_hash", salt + "$" + hashPassword(password, salt)}, {"remembered", ""}});
}

bool passwordMatches(const String& password) {
  const String stored = config::get("admin_hash");
  const int separator = stored.indexOf('$');
  if (separator < 0 || password.length() > kMaxPassword) return false;
  return sameText(hashPassword(password, stored.substring(0, separator)),
                  stored.substring(separator + 1));
}

void reply(int status, const JsonDocument& doc) {
  String text;
  serializeJson(doc, text);
  server.sendHeader("Cache-Control", "no-store");
  server.send(status, "application/json", text);
}

void fail(int status, const char* code) {
  JsonDocument doc;
  doc["error"] = code;
  reply(status, doc);
}

void ok() {
  JsonDocument doc;
  doc["ok"] = true;
  reply(200, doc);
}

// Replies with an error unless `code` is null.
void finish(const char* code) {
  if (!code) return ok();
  fail(strcmp(code, "storage_failed") == 0 ? 500 : 400, code);
}

bool readBody(JsonDocument& doc) {
  if (!deserializeJson(doc, server.arg("plain")) && doc.is<JsonObject>()) return true;
  fail(400, "invalid_json");
  return false;
}

void restartSoon() {
  restartPending = true;
  restartFrom = millis();
}

// --- Sessions ---

void endSessions() {
  for (Session& session : sessions) session.token = "";
}

String cookie(const char* name) {
  const String cookies = "; " + server.header("Cookie") + ";";
  const String prefix = "; " + String(name) + "=";
  const int at = cookies.indexOf(prefix);
  if (at < 0) return "";
  const int from = at + prefix.length();
  return cookies.substring(from, cookies.indexOf(';', from));
}

void setRememberCookie(const String& token, uint32_t seconds) {
  server.sendHeader("Set-Cookie", "remember=" + token + "; Max-Age=" + String(seconds) +
                                      "; HttpOnly; SameSite=Strict; Path=/");
}

// Only this hash is stored, so the settings file cannot be used to sign in.
std::string tokenHash(const String& token) {
  br_sha256_context context;
  uint8_t digest[br_sha256_SIZE];
  br_sha256_init(&context);
  br_sha256_update(&context, token.c_str(), token.length());
  br_sha256_out(&context, digest);
  return toHex(digest, 16).c_str();
}

void rememberDevice() {
  const uint32_t now = net::now();
  if (now == 0) return;  // The expiry needs a clock
  const String token = randomHex() + randomHex();
  const std::string list = devices::add(config::get("remembered").c_str(), tokenHash(token),
                                        now + kRememberSeconds, now, kMaxRemembered);
  if (config::set({{"remembered", list.c_str()}})) setRememberCookie(token, kRememberSeconds);
}

bool forgetDevice() {
  const String token = cookie("remember");
  if (token.isEmpty()) return true;
  const String stored = config::get("remembered");
  const String list = devices::remove(stored.c_str(), tokenHash(token), net::now()).c_str();
  if (list != stored && !config::set({{"remembered", list}})) return false;
  setRememberCookie("", 0);
  return true;
}

Session* currentSession() {
  static Session remembered;
  const String device = cookie("remember");
  if (!device.isEmpty() &&
      devices::contains(config::get("remembered").c_str(), tokenHash(device), net::now())) {
    return &remembered;
  }
  const String token = cookie("session");
  if (token.isEmpty()) return nullptr;
  for (Session& session : sessions) {
    if (session.token.isEmpty()) continue;
    if (millis() - session.usedAt > kSessionIdleMs) {
      session.token = "";
    } else if (sameText(session.token, token)) {
      return &session;
    }
  }
  return nullptr;
}

void startSession() {
  Session* chosen = &sessions[0];
  for (Session& session : sessions) {
    if (session.token.isEmpty()) {
      chosen = &session;
      break;
    }
    if (millis() - session.usedAt > millis() - chosen->usedAt) chosen = &session;
  }
  chosen->token = randomHex();
  chosen->usedAt = millis();
  server.sendHeader("Set-Cookie",
                    "session=" + chosen->token + "; HttpOnly; SameSite=Strict; Path=/");
}

// Checks a password with a limit on wrong attempts. Replies itself on failure.
bool checkPassword(const String& password) {
  if (failures >= kMaxFailures) {
    if (millis() - failedAt < kThrottleMs) {
      fail(429, "too_many_attempts");
      return false;
    }
    failures = 0;
  }
  if (passwordMatches(password)) {
    failures = 0;
    return true;
  }
  ++failures;
  failedAt = millis();
  fail(403, "wrong_password");
  return false;
}

// Other sites cannot send this header without permission, which we never give.
bool sentByPanel() { return server.header("X-Ringo") == "1"; }

// --- API ---

enum class Access { Public, Passive, Signed };  // Passive does not prolong the session

void api(const char* path, HTTPMethod method, Access access, std::function<void()> handler) {
  server.on(path, method, [=]() {
    if (net::pairing()) return fail(403, "pairing_active");
    if (method != HTTP_GET && !sentByPanel()) return fail(403, "forbidden");
    if (access != Access::Public) {
      Session* session = currentSession();
      if (!session) return fail(401, "unauthorized");
      if (access == Access::Signed) session->usedAt = millis();
    }
    handler();
  });
}

void getState() {
  JsonDocument doc;
  doc["setup"] = !hasPassword();
  doc["signed_in"] = currentSession() != nullptr;
  reply(200, doc);
}

void postSetup() {
  // Reject foreign host names, so a web page cannot reach us through its own DNS name.
  String host = server.hostHeader();
  const int colon = host.indexOf(':');
  if (colon >= 0) host.remove(colon);
  if (!host.equalsIgnoreCase("ringo.local") && host != WiFi.localIP().toString()) {
    return fail(403, "forbidden");
  }
  if (hasPassword()) return fail(409, "already_set");
  JsonDocument body;
  if (!readBody(body)) return;
  const String password = body["password"] | "";
  if (password.length() < kMinPassword || password.length() > kMaxPassword) {
    return fail(400, "weak_password");
  }
  if (!savePassword(password)) return fail(500, "storage_failed");
  startSession();
  ok();
}

void postLogin() {
  JsonDocument body;
  if (!readBody(body) || !checkPassword(body["password"] | "")) return;
  startSession();
  if (body["remember"] | false) rememberDevice();
  ok();
}

void postLogout() {
  const String token = cookie("session");
  for (Session& session : sessions) {
    if (!token.isEmpty() && sameText(session.token, token)) session.token = "";
  }
  if (!forgetDevice()) return fail(500, "storage_failed");
  ok();
}

void postPassword() {
  JsonDocument body;
  if (!readBody(body)) return;
  const String next = body["new"] | "";
  if (next.length() < kMinPassword || next.length() > kMaxPassword) {
    return fail(400, "weak_password");
  }
  if (!checkPassword(body["old"] | "")) return;
  if (!savePassword(next)) return fail(500, "storage_failed");
  endSessions();
  startSession();
  ok();
}

void getStatus() {
  JsonDocument doc;
  doc["device_name"] = config::get("device_name");
  doc["sip_state"] = calls::state();
  doc["sip_error"] = calls::error();
  doc["output_enabled"] = output::enabled();
  doc["any_caller_seconds"] = calls::anyCallerSecondsLeft();
  doc["reboot_needed"] = rebootNeeded;
  doc["time"] = net::now();
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["uptime_seconds"] = millis() / 1000;
  doc["free_heap"] = ESP.getFreeHeap();
  doc["version"] = FIRMWARE_COMMIT;
  doc["version_modified"] = FIRMWARE_MODIFIED;
  reply(200, doc);
}

bool editable(const config::Field& field) {
  return field.kind != config::Kind::Internal && strncmp(field.key, "wifi_", 5) != 0;
}

void getSettings() {
  JsonDocument doc;
  for (const config::Field* field : config::fields()) {
    if (!editable(*field)) continue;
    if (field->kind == config::Kind::Secret) {
      doc[String(field->key) + "_set"] = !config::get(field->key).isEmpty();
    } else {
      doc[field->key] = config::get(field->key);
    }
  }
  reply(200, doc);
}

void postSettings() {
  JsonDocument body;
  if (!readBody(body)) return;
  config::Changes changes;
  bool sipChanged = false;
  bool needsReboot = false;
  for (JsonPair pair : body.as<JsonObject>()) {
    const String key = pair.key().c_str();
    const String value = pair.value().as<String>();
    const config::Field* field = config::find(key);
    if (!field || !editable(*field) || !config::isValid(key, value)) {
      JsonDocument doc;
      doc["error"] = "invalid_setting";
      doc["field"] = key;
      return reply(400, doc);
    }
    if (value == config::get(field->key)) continue;
    sipChanged |= key.startsWith("sip_") || key == "ring_ms" || key == "end_mode";
    needsReboot |= key == "output_pin" || key == "output_level" || key == "timezone";
    changes.emplace_back(key, value);
  }
  if (!changes.empty() && !config::set(changes)) return fail(500, "storage_failed");
  rebootNeeded |= needsReboot;
  if (sipChanged) calls::restart();
  ok();
}

// Sent entry by entry: the whole list as one text could exhaust the memory.
void getNumbers() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "[");
  bool first = true;
  for (const access::Entry& entry : storage::entries()) {
    JsonDocument doc;
    doc["number"] = entry.number;
    doc["name"] = entry.name;
    doc["expires"] = entry.expires;
    // serializeJson() replaces the text, so the comma goes in afterwards.
    String text;
    serializeJson(doc, text);
    server.sendContent(first ? text : "," + text);
    first = false;
  }
  server.sendContent("]");
  server.sendContent("");
}

void postNumber() {
  JsonDocument body;
  if (!readBody(body)) return;
  access::Entry entry;
  entry.number = body["number"] | "";
  entry.name = body["name"] | "";
  entry.expires = body["expires"] | "";
  finish(storage::put(entry));
}

void deleteNumber() {
  JsonDocument body;
  if (!readBody(body)) return;
  finish(storage::remove(body["number"] | ""));
}

void getCalls() {
  JsonDocument doc;
  JsonArray list = doc.to<JsonArray>();
  for (const calls::Record& record : calls::log()) {
    JsonObject item = list.add<JsonObject>();
    item["time"] = record.time;
    item["number"] = record.number;
    item["result"] = record.result;
    // Only numbers on the list get a name, which may be empty.
    for (const access::Entry& entry : storage::entries()) {
      if (record.number == entry.number.c_str()) item["name"] = entry.name;
    }
  }
  reply(200, doc);
}

void postAnyCaller() {
  JsonDocument body;
  if (!readBody(body)) return;
  const long minutes = body["minutes"] | -1L;
  if (minutes < 0 || minutes > kMaxAnyCallerMinutes) return fail(400, "invalid_duration");
  calls::setAnyCaller(minutes);
  ok();
}

void postTrigger() {
  const output::Result result = output::trigger();
  if (result != output::Result::Triggered) return fail(409, output::name(result));
  calls::addRecord("", "manual");
  ok();
}

void postReboot() {
  ok();
  restartSoon();
}

void postFactoryReset() {
  JsonDocument body;
  if (!readBody(body) || !checkPassword(body["password"] | "")) return;
  calls::stop();
  endSessions();
  const bool numbersCleared = storage::clear();
  const bool logCleared = calls::clearLog();
  if (!config::clear() || !numbersCleared || !logCleared) return fail(500, "storage_failed");
  ok();
  restartSoon();
}

// --- Firmware update ---

void receiveUpdate() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    uploadError = nullptr;
    Session* session = currentSession();
    uploadAllowed = !net::pairing() && sentByPanel() && session;
    if (!uploadAllowed) return;
    session->usedAt = millis();
    calls::stop();
    const uint32_t space = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(space)) uploadError = "update_failed";
  } else if (!uploadAllowed || uploadError) {
    return;
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      uploadError = "update_failed";
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!Update.end(true)) uploadError = "update_failed";
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    uploadAllowed = false;
    calls::restart();
  }
}

void finishUpdate() {
  const bool allowed = uploadAllowed;
  uploadAllowed = false;
  if (!allowed) return fail(401, "unauthorized");
  if (uploadError) {
    Update.end();  // Discards the partial image
    calls::restart();
    return fail(400, uploadError);
  }
  Serial.println("[web] firmware updated");
  ok();
  restartSoon();
}

// --- Pairing portal ---

void getNetworks() {
  if (!net::pairing()) return fail(403, "forbidden");
  JsonDocument doc;
  const int found = WiFi.scanComplete();
  doc["scanning"] = found < 0;
  JsonArray list = doc["networks"].to<JsonArray>();
  for (int i = 0; i < found && i < 20; ++i) {
    if (!WiFi.SSID(i).isEmpty()) list.add(WiFi.SSID(i));
  }
  // A scan would break a connection attempt.
  const net::Join join = net::joinState();
  const bool busy = join == net::Join::Connecting || join == net::Join::Connected;
  if (found == WIFI_SCAN_FAILED && !busy) WiFi.scanNetworks(true);
  reply(200, doc);
}

void postNetwork() {
  if (!net::pairing() || !sentByPanel()) return fail(403, "forbidden");
  JsonDocument body;
  if (!readBody(body)) return;
  const String ssid = body["ssid"] | "";
  const String password = body["password"] | "";
  const bool lengthOk = password.isEmpty() || password.length() >= 8;
  if (ssid.isEmpty() || !lengthOk || !config::isValid("wifi_ssid", ssid) ||
      !config::isValid("wifi_pass", password)) {
    return fail(400, "invalid_wifi");
  }
  net::tryNetwork(ssid, password);
  ok();
}

void getJoin() {
  if (!net::pairing()) return fail(403, "forbidden");
  JsonDocument doc;
  const char* state = "failed";
  switch (net::joinState()) {
    case net::Join::Idle: state = "idle"; break;
    case net::Join::Connecting: state = "connecting"; break;
    case net::Join::Connected:
      state = "connected";
      doc["ip"] = WiFi.localIP().toString();
      break;
    case net::Join::WrongPassword: doc["error"] = "wifi_wrong_password"; break;
    case net::Join::NotFound: doc["error"] = "wifi_not_found"; break;
    case net::Join::Failed: doc["error"] = "wifi_failed"; break;
    case net::Join::StorageFailed: doc["error"] = "storage_failed"; break;
  }
  doc["state"] = state;
  reply(200, doc);
}

PGM_P strings() {
  String language = config::get("language");
  if (language == "auto") language = server.header("Accept-Language").substring(0, 2);
  return language.equalsIgnoreCase("pl") ? kStringsPl : kStringsEn;
}

void sendPage(PGM_P page, const char* type) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Frame-Options", "DENY");
  server.send_P(200, type, page);
}

void notFound() {
  if (net::pairing()) {
    // Once paired, pass the phones' internet checks, so their sign-in window can be
    // closed without questions.
    if (net::joinState() == net::Join::Connected) {
      if (server.uri() == "/hotspot-detect.html") {
        server.send(200, "text/html",
                    "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
        return;
      }
      if (server.uri() == "/generate_204") {
        server.send(204, "text/plain", "");
        return;
      }
    }
    // Makes phones open the portal by themselves.
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
    return;
  }
  fail(404, "not_found");
}

}  // namespace

namespace web {

void begin() {
  server.collectHeaders("Cookie", "X-Ringo", "Accept-Language");
  server.on("/", HTTP_GET, [] {
    sendPage(net::pairing() ? kPortalPage : kPanelPage, "text/html; charset=utf-8");
  });
  server.on("/strings.js", HTTP_GET,
            [] { sendPage(strings(), "application/javascript; charset=utf-8"); });
  server.on("/style.css", HTTP_GET, [] { sendPage(kStyle, "text/css; charset=utf-8"); });
  server.on("/icon.svg", HTTP_GET, [] { sendPage(kIcon, "image/svg+xml"); });

  server.on("/api/wifi", HTTP_GET, getNetworks);
  server.on("/api/wifi", HTTP_POST, postNetwork);
  server.on("/api/wifi/status", HTTP_GET, getJoin);

  api("/api/state", HTTP_GET, Access::Public, getState);
  api("/api/setup", HTTP_POST, Access::Public, postSetup);
  api("/api/login", HTTP_POST, Access::Public, postLogin);
  api("/api/logout", HTTP_POST, Access::Signed, postLogout);
  api("/api/password", HTTP_POST, Access::Signed, postPassword);
  api("/api/status", HTTP_GET, Access::Passive, getStatus);
  api("/api/settings", HTTP_GET, Access::Signed, getSettings);
  api("/api/settings", HTTP_POST, Access::Signed, postSettings);
  api("/api/numbers", HTTP_GET, Access::Signed, getNumbers);
  api("/api/numbers", HTTP_POST, Access::Signed, postNumber);
  api("/api/numbers/delete", HTTP_POST, Access::Signed, deleteNumber);
  api("/api/calls", HTTP_GET, Access::Passive, getCalls);
  api("/api/any_caller", HTTP_POST, Access::Signed, postAnyCaller);
  api("/api/trigger", HTTP_POST, Access::Signed, postTrigger);
  api("/api/reboot", HTTP_POST, Access::Signed, postReboot);
  api("/api/factory_reset", HTTP_POST, Access::Signed, postFactoryReset);
  server.on("/api/update", HTTP_POST, finishUpdate, receiveUpdate);
  server.onNotFound(notFound);
  server.begin();
}

void loop() {
  server.handleClient();
  if (restartPending && millis() - restartFrom > 1000) ESP.restart();
}

void resetPassword() {
  endSessions();
  failures = 0;
  Serial.println(config::set({{"admin_hash", ""}, {"remembered", ""}}) ? "[web] admin password reset"
                                                   : "[web] admin password reset failed");
}

}  // namespace web
