#include "config.h"

#include <LittleFS.h>

namespace {

using config::Field;
using config::Kind;

constexpr Field kFields[] = {
    {"wifi_ssid", Kind::Text, "", 0, 32, ""},
    {"wifi_pass", Kind::Secret, "", 0, 64, ""},
    {"sip_server", Kind::Token, "", 0, 100, ""},
    {"sip_port", Kind::Number, "5060", 1, 65535, ""},
    {"sip_user", Kind::Token, "", 0, 64, ""},
    {"sip_pass", Kind::Secret, "", 0, 100, ""},
    {"ring_ms", Kind::Number, "3000", 1000, 15000, ""},
    {"end_mode", Kind::Choice, "603", 0, 0, "603|480|486|answer"},
    {"device_name", Kind::Text, "Ringo", 0, 40, ""},
    {"pulse_ms", Kind::Number, "800", 200, 3000, ""},
    {"lockout_ms", Kind::Number, "5000", 2000, 30000, ""},
    // Only pins that stay idle while the board boots.
    {"output_pin", Kind::Choice, "5", 0, 0, "5|4"},
    // Active level. Needs the external resistor to hold the opposite level.
    {"output_level", Kind::Choice, "high", 0, 0, "high|low"},
    // Panel language. "auto" follows the browser.
    {"language", Kind::Choice, "auto", 0, 0, "auto|pl|en"},
    {"timezone", Kind::Text, "CET-1CEST,M3.5.0,M10.5.0/3", 0, 60, ""},
    {"admin_hash", Kind::Internal, "", 0, 120, ""},
    {"remembered", Kind::Internal, "", 0, 300, ""},  // Devices that stay signed in
};
constexpr size_t kFieldCount = sizeof(kFields) / sizeof(kFields[0]);
constexpr size_t kMaxLine = 160;

// One "key=value" per line. Holds passwords: the web server must never serve it.
constexpr char kPath[] = "/settings.txt";
constexpr char kTempPath[] = "/settings.tmp";

String values[kFieldCount];  // Empty means not set
bool mounted = false;
String line;
bool overflow = false;

// Returns kFieldCount for an unknown key.
size_t indexOf(const String& key) {
  size_t i = 0;
  while (i < kFieldCount && key != kFields[i].key) ++i;
  return i;
}

bool isSecret(const Field& field) {
  return field.kind == Kind::Secret || field.kind == Kind::Internal;
}

void load() {
  File file = LittleFS.open(kPath, "r");
  if (!file) return;
  while (file.available()) {
    const String entry = file.readStringUntil('\n');
    const int separator = entry.indexOf('=');
    if (separator < 0) continue;
    const size_t i = indexOf(entry.substring(0, separator));
    if (i < kFieldCount) values[i] = entry.substring(separator + 1);
  }
  file.close();
}

// Writes a temporary file and renames it, so a power loss keeps the old settings.
bool save() {
  if (!mounted) return false;
  File file = LittleFS.open(kTempPath, "w");
  if (!file) return false;
  bool ok = true;
  for (size_t i = 0; i < kFieldCount; ++i) {
    if (values[i].isEmpty()) continue;
    const String entry = String(kFields[i].key) + '=' + values[i] + '\n';
    ok = file.print(entry) == entry.length() && ok;
  }
  file.close();
  return ok && LittleFS.rename(kTempPath, kPath);
}

void show() {
  for (const Field& field : kFields) {
    const String value = config::get(field.key);
    const char* text = value.isEmpty() ? "(not set)" : isSecret(field) ? "(set)" : value.c_str();
    Serial.printf("%s = %s\n", field.key, text);
  }
}

void execute(const String& command) {
  if (command == "show") {
    show();
  } else if (command == "clear") {
    Serial.println(config::clear() ? "cleared, type: reboot" : "error: write failed");
  } else if (command == "reboot") {
    ESP.restart();
  } else if (command.startsWith("set ")) {
    const String rest = command.substring(4);
    const int space = rest.indexOf(' ');
    const String key = space < 0 ? rest : rest.substring(0, space);
    const String value = space < 0 ? String("") : rest.substring(space + 1);
    const Field* field = config::find(key);
    // Never echo the value: it may be a password.
    if (!field || field->kind == Kind::Internal) {
      Serial.println("error: unknown key");
    } else if (!config::isValid(key, value)) {
      Serial.println("error: invalid value");
    } else {
      Serial.println(config::set({{key, value}}) ? "saved, type reboot to apply"
                                                 : "error: write failed");
    }
  } else {
    Serial.println("commands: show | set <key> <value> | clear | reboot");
    show();
  }
}

}  // namespace

namespace config {

void begin() {
  // Formats the file system on first boot.
  mounted = LittleFS.begin();
  if (mounted) {
    load();
  } else {
    Serial.println("[config] file system error, settings unavailable");
  }
}

const std::vector<const Field*>& fields() {
  static const std::vector<const Field*> all = [] {
    std::vector<const Field*> list;
    for (const Field& field : kFields) list.push_back(&field);
    return list;
  }();
  return all;
}

const Field* find(const String& key) {
  const size_t i = indexOf(key);
  return i < kFieldCount ? &kFields[i] : nullptr;
}

bool isValid(const String& key, const String& value) {
  const Field* field = find(key);
  if (!field) return false;
  if (value.isEmpty()) return true;
  if (field->kind == Kind::Number) {
    if (value.length() > 6) return false;
    for (const char c : value) {
      if (!isDigit(c)) return false;
    }
    return value.toInt() >= field->min && value.toInt() <= field->max;
  }
  if (field->kind == Kind::Choice) {
    return value.indexOf('|') < 0 &&
           ("|" + String(field->choices) + "|").indexOf("|" + value + "|") >= 0;
  }
  if (value.length() > static_cast<size_t>(field->max)) return false;
  for (const char c : value) {
    if (static_cast<uint8_t>(c) < 0x20 || c == 0x7f) return false;
    if (field->kind == Kind::Token && strchr(" \"<>;,", c)) return false;
  }
  return true;
}

String get(const char* key) {
  const size_t i = indexOf(key);
  if (i == kFieldCount) return "";
  return values[i].isEmpty() ? String(kFields[i].fallback) : values[i];
}

long getNumber(const char* key) {
  const String value = get(key);
  const Field* field = find(key);
  if (!field) return 0;
  return isValid(key, value) ? value.toInt() : String(field->fallback).toInt();
}

bool set(const Changes& changes) {
  for (const auto& change : changes) {
    if (!isValid(change.first, change.second)) return false;
  }
  Changes previous;
  for (const auto& change : changes) {
    String& value = values[indexOf(change.first)];
    previous.emplace_back(change.first, value);
    value = change.second;
  }
  if (save()) return true;
  for (auto old = previous.rbegin(); old != previous.rend(); ++old) {
    values[indexOf(old->first)] = old->second;
  }
  return false;
}

bool clear() {
  for (String& value : values) value = "";
  return save();
}

void pollSerial() {
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r' || c == '\n') {
      if (overflow) {
        Serial.println("error: line too long");
      } else if (!line.isEmpty()) {
        execute(line);
      }
      line = "";
      overflow = false;
    } else if (line.length() < kMaxLine) {
      line += c;
    } else {
      overflow = true;
    }
  }
}

}  // namespace config
